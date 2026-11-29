// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_MUTEX_BACKEND_H
#define SANC_NATIVE_MUTEX_BACKEND_H
#include "native_wait.h"
#include <limits.h>
#include <string.h>
/* The lock protecting metadata is never held across guest execution. A
 * condition wait atomically releases its logical guest mutex while holding
 * the condition gate, and reacquires it even on timeout. */
typedef struct {
    SancWaitMutex gate;
    SancWaitCond available;
    SancWaitThread owner;
    unsigned depth, waiters, condition_users;
    int type;
} SancGuestNativeMutex;
typedef struct { SancWaitMutex gate; SancWaitCond changed; unsigned waiters; } SancGuestNativeCond;
static inline uintptr_t sanc_mutex_ptr_load(void *volatile *p) {
#ifdef _WIN32
    return (uintptr_t)InterlockedCompareExchangePointer(p,NULL,NULL);
#else
    return (uintptr_t)__atomic_load_n(p,__ATOMIC_ACQUIRE);
#endif
}
static inline void sanc_mutex_ptr_store(void *volatile *p,void *v) {
#ifdef _WIN32
    InterlockedExchangePointer(p,v);
#else
    __atomic_store_n(p,v,__ATOMIC_RELEASE);
#endif
}
static inline void sanc_mutex_count(size_t *p) {
#ifdef _WIN32
    InterlockedIncrement64((volatile LONG64 *)p);
#else
    __atomic_fetch_add(p,1,__ATOMIC_RELAXED);
#endif
}
static inline size_t sanc_mutex_read_count(size_t *p) {
#ifdef _WIN32
    return (size_t)InterlockedCompareExchange64((volatile LONG64 *)p,0,0);
#else
    return __atomic_load_n(p,__ATOMIC_RELAXED);
#endif
}
static inline int sanc_guest_mutex_init(SancGuestNativeMutex *m,int type) {
    memset(m,0,sizeof(*m)); m->type=type;
    int e=sanc_wait_mutex_init(&m->gate); if(e) return e;
    e=sanc_wait_cond_init(&m->available); if(e) sanc_wait_mutex_destroy(&m->gate);
    return e;
}
static inline int sanc_guest_mutex_lock(SancGuestNativeMutex *m,int try_only,const struct timespec *end) {
    SancWaitThread self=sanc_wait_self(); int e=0;
    sanc_wait_lock(&m->gate);
    if (m->depth && sanc_wait_equal(m->owner,self)) {
        if (m->type==2) { if(m->depth==UINT_MAX) e=EAGAIN; else ++m->depth; goto done; }
        if (try_only) { e=EBUSY; goto done; }
        if (m->type!=3) { e=EDEADLK; goto done; }
    }
    if (try_only && m->depth) { e=EBUSY; goto done; }
    ++m->waiters;
    while (m->depth && !e) e=end?sanc_wait_timedwait(&m->available,&m->gate,end):sanc_wait_wait(&m->available,&m->gate);
    --m->waiters;
    if(!e) { m->owner=self; m->depth=1; }
done:
    sanc_wait_unlock(&m->gate); return e;
}
static inline int sanc_guest_mutex_unlock(SancGuestNativeMutex *m) {
    int e=0; sanc_wait_lock(&m->gate);
    if(!m->depth || !sanc_wait_equal(m->owner,sanc_wait_self())) e=EPERM;
    else if(!--m->depth) sanc_wait_signal(&m->available);
    sanc_wait_unlock(&m->gate); return e;
}
static inline int sanc_guest_mutex_destroy(SancGuestNativeMutex *m) {
    sanc_wait_lock(&m->gate); int busy=m->depth || m->waiters || m->condition_users;
    sanc_wait_unlock(&m->gate); if(busy) return EBUSY;
    int e=sanc_wait_cond_destroy(&m->available); return e?e:sanc_wait_mutex_destroy(&m->gate);
}
static inline int sanc_guest_cond_init(SancGuestNativeCond *c) {
    c->waiters=0; int e=sanc_wait_mutex_init(&c->gate); if(e) return e;
    e=sanc_wait_cond_init(&c->changed); if(e) sanc_wait_mutex_destroy(&c->gate); return e;
}
static inline int sanc_guest_cond_destroy(SancGuestNativeCond *c) {
    sanc_wait_lock(&c->gate); int busy=c->waiters!=0; sanc_wait_unlock(&c->gate);
    if(busy) return EBUSY;
    int e=sanc_wait_cond_destroy(&c->changed); return e?e:sanc_wait_mutex_destroy(&c->gate);
}
static inline int sanc_guest_cond_signal(SancGuestNativeCond *c,int broadcast) {
    sanc_wait_lock(&c->gate); int e=0;
    if(broadcast) sanc_wait_broadcast(&c->changed); else e=sanc_wait_signal(&c->changed);
    sanc_wait_unlock(&c->gate); return e;
}
static inline int sanc_guest_cond_wait(SancGuestNativeCond *c,SancGuestNativeMutex *m,const struct timespec *end) {
    sanc_wait_lock(&c->gate); sanc_wait_lock(&m->gate);
    if(m->depth!=1 || !sanc_wait_equal(m->owner,sanc_wait_self())) {
        sanc_wait_unlock(&m->gate); sanc_wait_unlock(&c->gate); return EINVAL;
    }
    ++m->condition_users; ++c->waiters; m->depth=0; sanc_wait_signal(&m->available);
    sanc_wait_unlock(&m->gate);
    int e=end?sanc_wait_timedwait(&c->changed,&c->gate,end):sanc_wait_wait(&c->changed,&c->gate);
    --c->waiters; sanc_wait_unlock(&c->gate);
    int reacquire=sanc_guest_mutex_lock(m,0,NULL);
    sanc_wait_lock(&m->gate); --m->condition_users; sanc_wait_unlock(&m->gate);
    return reacquire?reacquire:e;
}
#endif
