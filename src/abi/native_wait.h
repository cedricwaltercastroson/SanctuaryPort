// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_WAIT_H
#define SANC_NATIVE_WAIT_H
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
typedef SRWLOCK SancWaitMutex;
typedef CONDITION_VARIABLE SancWaitCond;
typedef DWORD SancWaitThread;
#define SANC_WAIT_MUTEX_INIT SRWLOCK_INIT
static inline int sanc_wait_mutex_init(SancWaitMutex *p) { InitializeSRWLock(p); return 0; }
static inline int sanc_wait_mutex_destroy(SancWaitMutex *p) { (void)p; return 0; }
static inline void sanc_wait_lock(SancWaitMutex *p) { AcquireSRWLockExclusive(p); }
static inline void sanc_wait_unlock(SancWaitMutex *p) { ReleaseSRWLockExclusive(p); }
static inline int sanc_wait_cond_init(SancWaitCond *p) { InitializeConditionVariable(p); return 0; }
static inline int sanc_wait_cond_destroy(SancWaitCond *p) { (void)p; return 0; }
static inline int sanc_wait_signal(SancWaitCond *p) { WakeConditionVariable(p); return 0; }
static inline void sanc_wait_broadcast(SancWaitCond *p) { WakeAllConditionVariable(p); }
static inline SancWaitThread sanc_wait_self(void) { return GetCurrentThreadId(); }
static inline int sanc_wait_equal(SancWaitThread a,SancWaitThread b) { return a==b; }
static inline uint64_t sanc_wait_now_ns(void) {
    FILETIME ft; GetSystemTimePreciseAsFileTime(&ft);
    uint64_t t=((uint64_t)ft.dwHighDateTime<<32)|ft.dwLowDateTime;
    return (t-UINT64_C(116444736000000000))*100;
}
static inline int sanc_wait_wait(SancWaitCond *c,SancWaitMutex *m) {
    return SleepConditionVariableSRW(c,m,INFINITE,0) ? 0 : EINVAL;
}
#else
// Portable harness: use native POSIX primitives; production Windows uses SRWLOCK above.
#include <pthread.h>
typedef pthread_mutex_t SancWaitMutex;
typedef pthread_cond_t SancWaitCond;
typedef pthread_t SancWaitThread;
#define SANC_WAIT_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
static inline int sanc_wait_mutex_init(SancWaitMutex *p) { return pthread_mutex_init(p,NULL); }
static inline int sanc_wait_mutex_destroy(SancWaitMutex *p) { return pthread_mutex_destroy(p); }
static inline void sanc_wait_lock(SancWaitMutex *p) { if (pthread_mutex_lock(p)) abort(); }
static inline void sanc_wait_unlock(SancWaitMutex *p) { if (pthread_mutex_unlock(p)) abort(); }
static inline int sanc_wait_cond_init(SancWaitCond *p) { return pthread_cond_init(p,NULL); }
static inline int sanc_wait_cond_destroy(SancWaitCond *p) { return pthread_cond_destroy(p); }
static inline int sanc_wait_signal(SancWaitCond *p) { return pthread_cond_signal(p); }
static inline void sanc_wait_broadcast(SancWaitCond *p) { if (pthread_cond_broadcast(p)) abort(); }
static inline SancWaitThread sanc_wait_self(void) { return pthread_self(); }
static inline int sanc_wait_equal(SancWaitThread a,SancWaitThread b) { return pthread_equal(a,b); }
static inline uint64_t sanc_wait_now_ns(void) {
    struct timespec t; if (clock_gettime(CLOCK_REALTIME,&t)) abort();
    return (uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;
}
static inline int sanc_wait_wait(SancWaitCond *c,SancWaitMutex *m) { return pthread_cond_wait(c,m); }
#endif
// Convert an absolute UTC deadline to a bounded interval without wrapping or truncating.
static inline int sanc_wait_deadline(const struct timespec *t,uint64_t *out) {
    if (!t || t->tv_nsec<0 || t->tv_nsec>=1000000000) return EINVAL;
    if (t->tv_sec<0) { *out=0; return 0; }
    uint64_t s=(uint64_t)t->tv_sec, ns=(uint64_t)t->tv_nsec;
    *out=s>(UINT64_MAX-ns)/UINT64_C(1000000000) ? UINT64_MAX : s*UINT64_C(1000000000)+ns;
    return 0;
}
static inline uint32_t sanc_wait_interval_ms(uint64_t now,uint64_t end) {
    if (end<=now) return 0;
    uint64_t n=end-now, ms=n/1000000+(n%1000000!=0);
    return ms>=UINT32_MAX ? UINT32_MAX-1 : (uint32_t)ms;
}
static inline int sanc_wait_timedwait(SancWaitCond *c,SancWaitMutex *m,const struct timespec *t) {
    uint64_t end; int e=sanc_wait_deadline(t,&end); if (e) return e;
#ifdef _WIN32
    for (;;) {
        uint32_t ms=sanc_wait_interval_ms(sanc_wait_now_ns(),end);
        if (!ms) return ETIMEDOUT;
        if (SleepConditionVariableSRW(c,m,ms,0)) return 0;
        if (GetLastError()!=ERROR_TIMEOUT) return EINVAL;
        // Windows may round a wait or the system UTC clock may change.
    }
#else
    if (end<=sanc_wait_now_ns()) return ETIMEDOUT;
    return pthread_cond_timedwait(c,m,t);
#endif
}
#endif
