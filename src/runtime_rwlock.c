/* Linux rwlocks behind PS4 pointer-to-handle ABI. The registry protects
   lifetime, static initialization and ownership; waiting happens outside it. */
#define _GNU_SOURCE
#if defined(SANC_NATIVE_RWLOCK)
#include "abi/native_module.h"
#define MOD_DEF SANC_MODULE_DEF
#define MOD_IMPL(name) sanc_host_rwlock_##name
#define MOD_ENTRY(name) sanc_guest_rwlock_##name
#define SANC_EXPORT(name, arity) void sanc_guest_rwlock_##name(void);
#include "abi/rwlock_exports.inc"
#undef SANC_EXPORT
#else
#include "runtime.h"
#define MOD_DEF static ABI
#define MOD_IMPL(name) name
#define MOD_ENTRY(name) name
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(SANC_NATIVE_RWLOCK)
#include "abi/native_wait.h"
#else
#include <pthread.h>
#endif
#include <errno.h>
#include <limits.h>
#ifndef SANC_NATIVE_RWLOCK
#define SancWaitThread pthread_t
#define SancWaitMutex pthread_mutex_t
#define SANC_WAIT_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#define sanc_wait_lock pthread_mutex_lock
#define sanc_wait_unlock pthread_mutex_unlock
#define sanc_wait_equal pthread_equal
#define sanc_wait_self pthread_self
#endif
typedef struct Holder {
    SancWaitThread thread;
    unsigned readers, writer, pending;
    struct Holder *next;
} Holder;
typedef struct Rwlock {
#ifdef SANC_NATIVE_RWLOCK
    // SRW locks themselves cannot be acquired recursively in shared mode.
    // Keep the guest's recursive-read semantics with counts under registry_lock.
    SancWaitCond changed;
    size_t active_readers;
    int active_writer;
#else
    pthread_rwlock_t native;
#endif
    Holder *holders;
    unsigned inflight;
    struct Rwlock *next;
} Rwlock;
typedef struct { int64_t seconds, nanoseconds; } GuestTime;
static SancWaitMutex registry_lock = SANC_WAIT_MUTEX_INIT;
static Rwlock *registry;
static size_t created, reads, writes, unlocks;
static int32_t error(int e) {
    if (!e) return 0;
    unsigned code;
    switch(e) {
    case EPERM: code=1; break;
    case EDEADLK: code=11; break;
    case ENOMEM: code=12; break;
    case EBUSY: code=16; break;
    case EINVAL: code=22; break;
    case EAGAIN: code=35; break;
    case ETIMEDOUT: code=60; break;
    default: fprintf(stderr,"STOP: unmapped rwlock error %d\n",e); exit(21);
    }
    return (int32_t)(UINT32_C(0x80020000)|code);
}
/* All helpers ending in _locked require registry_lock. */
static Rwlock *find_locked(Rwlock *handle) {
    for (Rwlock *r=registry; r; r=r->next) if (r==handle) return r;
    return NULL;
}
static int create_locked(Rwlock **out) {
    Rwlock *r=calloc(1,sizeof(*r));
    if (!r) return ENOMEM;
#ifdef SANC_NATIVE_RWLOCK
    int e=sanc_wait_cond_init(&r->changed);
#else
    int e=pthread_rwlock_init(&r->native,NULL);
#endif
    if (e) { free(r); return e; }
    r->next=registry; registry=r; *out=r; ++created; return 0;
}
MOD_DEF int32_t MOD_IMPL(rw_init)(Rwlock **out, void *const *attr, const char *name) {
    (void)name;
    if (!out || (attr && !*attr)) return error(EINVAL);
    if (attr) { fputs("STOP: non-default PS4 rwlock attributes are not implemented\n",stderr); exit(21); }
    sanc_wait_lock(&registry_lock);
    /* POSIX allows uninitialized storage, so never read *out during init. */
    int e=create_locked(out);
    sanc_wait_unlock(&registry_lock); return error(e);
}
static void prune_locked(Rwlock *r, Holder *h) {
    if (h->readers || h->writer || h->pending) return;
    Holder **link=&r->holders;
    while (*link!=h) link=&(*link)->next;
    *link=h->next; free(h);
}
enum Operation { READ, WRITE, TRY_READ, TRY_WRITE, TIMED_READ, TIMED_WRITE };
static int32_t acquire(Rwlock **handle, enum Operation op, const GuestTime *time) {
    if (!handle) return error(EINVAL);
    int writer=op==WRITE || op==TRY_WRITE || op==TIMED_WRITE;
    int attempt=op==TRY_READ || op==TRY_WRITE;
    int timed=op==TIMED_READ || op==TIMED_WRITE;
    sanc_wait_lock(&registry_lock);
    int e=0;
    if (!*handle) e=create_locked(handle);
    Rwlock *r=e ? NULL : find_locked(*handle);
    if (!r) { sanc_wait_unlock(&registry_lock); return error(e ? e : EINVAL); }
    Holder *h=r->holders;
    while (h && !sanc_wait_equal(h->thread,sanc_wait_self())) h=h->next;
    if (h && (h->writer || (writer && h->readers))) {
        sanc_wait_unlock(&registry_lock); return error(attempt ? EBUSY : EDEADLK);
    }
    if (h && h->readers==UINT_MAX) { sanc_wait_unlock(&registry_lock); return error(EAGAIN); }
    if (!h) {
        h=calloc(1,sizeof(*h));
        if (!h) { sanc_wait_unlock(&registry_lock); return error(ENOMEM); }
        h->thread=sanc_wait_self(); h->next=r->holders; r->holders=h;
    }
    ++r->inflight; ++h->pending;
#ifdef SANC_NATIVE_RWLOCK
    // Waiting atomically drops the registry mutex and reacquires it on return.
    // inflight keeps the object alive for the entire wait.
    while (r->active_writer || (writer && r->active_readers)) {
        if (attempt) { e=EBUSY; break; }
        if (timed) {
            if (!time || time->nanoseconds<0 || time->nanoseconds>=1000000000) { e=EINVAL; break; }
            struct timespec deadline={.tv_sec=(time_t)time->seconds,.tv_nsec=(long)time->nanoseconds};
            e=sanc_wait_timedwait(&r->changed,&registry_lock,&deadline);
            if (e==ETIMEDOUT && !r->active_writer && (!writer || !r->active_readers)) e=0;
        } else e=sanc_wait_wait(&r->changed,&registry_lock);
        if (e) break;
    }
    if (!e) {
        if (writer) r->active_writer=1;
        else if (r->active_readers==SIZE_MAX) e=EAGAIN;
        else ++r->active_readers;
    }
#else
    sanc_wait_unlock(&registry_lock);
    /* Timed operations first try the lock, matching POSIX timeout validation. */
    if (attempt || timed) e=writer ? pthread_rwlock_trywrlock(&r->native) : pthread_rwlock_tryrdlock(&r->native);
    else e=writer ? pthread_rwlock_wrlock(&r->native) : pthread_rwlock_rdlock(&r->native);
    if (timed && e==EBUSY) {
        if (!time || time->nanoseconds<0 || time->nanoseconds>=1000000000) e=EINVAL;
        else {
            struct timespec deadline={.tv_sec=(time_t)time->seconds,.tv_nsec=(long)time->nanoseconds};
            e=writer ? pthread_rwlock_timedwrlock(&r->native,&deadline) : pthread_rwlock_timedrdlock(&r->native,&deadline);
        }
    }
    sanc_wait_lock(&registry_lock);
#endif
    --r->inflight; --h->pending;
    if (!e) {
        if (writer) { h->writer=1; ++writes; }
        else { ++h->readers; ++reads; }
    }
    prune_locked(r,h);
    sanc_wait_unlock(&registry_lock); return error(e);
}
MOD_DEF int32_t MOD_IMPL(rw_read)(Rwlock **r) { return acquire(r,READ,NULL); }
MOD_DEF int32_t MOD_IMPL(rw_write)(Rwlock **r) { return acquire(r,WRITE,NULL); }
MOD_DEF int32_t MOD_IMPL(rw_tryread)(Rwlock **r) { return acquire(r,TRY_READ,NULL); }
MOD_DEF int32_t MOD_IMPL(rw_trywrite)(Rwlock **r) { return acquire(r,TRY_WRITE,NULL); }
MOD_DEF int32_t MOD_IMPL(rw_timedread)(Rwlock **r,const GuestTime *t) { return acquire(r,TIMED_READ,t); }
MOD_DEF int32_t MOD_IMPL(rw_timedwrite)(Rwlock **r,const GuestTime *t) { return acquire(r,TIMED_WRITE,t); }
MOD_DEF int32_t MOD_IMPL(rw_unlock)(Rwlock **handle) {
    if (!handle) return error(EINVAL);
    sanc_wait_lock(&registry_lock);
    Rwlock *r=find_locked(*handle);
    if (!r) { sanc_wait_unlock(&registry_lock); return error(EINVAL); }
    Holder *h=r->holders;
    while (h && !sanc_wait_equal(h->thread,sanc_wait_self())) h=h->next;
    if (!h || (!h->readers && !h->writer)) { sanc_wait_unlock(&registry_lock); return error(EPERM); }
#ifdef SANC_NATIVE_RWLOCK
    int e=0;
    if (h->writer) r->active_writer=0; else --r->active_readers;
    sanc_wait_broadcast(&r->changed);
#else
    int e=pthread_rwlock_unlock(&r->native);
#endif
    if (!e) { if (h->writer) h->writer=0; else --h->readers; ++unlocks; }
    prune_locked(r,h);
    sanc_wait_unlock(&registry_lock); return error(e);
}
MOD_DEF int32_t MOD_IMPL(rw_destroy)(Rwlock **handle) {
    if (!handle) return error(EINVAL);
    sanc_wait_lock(&registry_lock);
    if (!*handle) { sanc_wait_unlock(&registry_lock); return 0; }
    Rwlock *r=find_locked(*handle);
    if (!r) { sanc_wait_unlock(&registry_lock); return error(EINVAL); }
    if (r->inflight || r->holders) { sanc_wait_unlock(&registry_lock); return error(EBUSY); }
#ifdef SANC_NATIVE_RWLOCK
    int e=sanc_wait_cond_destroy(&r->changed);
#else
    int e=pthread_rwlock_destroy(&r->native);
#endif
    if (!e) {
        Rwlock **link=&registry;
        while (*link!=r) link=&(*link)->next;
        *link=r->next; free(r); *handle=(Rwlock *)(uintptr_t)1;
    }
    sanc_wait_unlock(&registry_lock); return error(e);
}
uintptr_t runtime_rwlock_resolve(const char *name) {
#ifdef SANC_NATIVE_RWLOCK
    if (!name) return 0;
#endif
    if (!strcmp(name,"6ULAa0fq4jA#libkernel")) return (uintptr_t)MOD_ENTRY(rw_init);
    if (!strcmp(name,"BB+kb08Tl9A#libkernel")) return (uintptr_t)MOD_ENTRY(rw_destroy);
    if (!strcmp(name,"Ox9i0c7L5w0#libkernel")) return (uintptr_t)MOD_ENTRY(rw_read);
    if (!strcmp(name,"mqdNorrB+gI#libkernel")) return (uintptr_t)MOD_ENTRY(rw_write);
    if (!strcmp(name,"XD3mDeybCnk#libkernel")) return (uintptr_t)MOD_ENTRY(rw_tryread);
    if (!strcmp(name,"bIHoZCTomsI#libkernel")) return (uintptr_t)MOD_ENTRY(rw_trywrite);
    if (!strcmp(name,"+L98PIbGttk#libkernel")) return (uintptr_t)MOD_ENTRY(rw_unlock);
    if (!strcmp(name,"iPtZRWICjrM#libkernel")) return (uintptr_t)MOD_ENTRY(rw_timedread);
    if (!strcmp(name,"adh--6nIqTk#libkernel")) return (uintptr_t)MOD_ENTRY(rw_timedwrite);
    return 0;
}
void runtime_rwlock_report(void) {
    sanc_wait_lock(&registry_lock);
    printf("Runtime: rwlocks created=%zu, reads=%zu, writes=%zu, unlocks=%zu\n",created,reads,writes,unlocks);
    sanc_wait_unlock(&registry_lock);
}

