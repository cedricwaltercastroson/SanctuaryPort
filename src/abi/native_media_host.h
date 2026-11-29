// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_MEDIA_HOST_H
#define SANC_NATIVE_MEDIA_HOST_H
/* Private host adapters for the migrated service modules. No POSIX ABI or
 * pthread library is exposed to the guest. Include Winsock2 first if used. */
#include <windows.h>
#include <process.h>
#include <stdint.h>
#include <stdlib.h>
#include "native_wait.h"
typedef SancWaitMutex pthread_mutex_t;
#define PTHREAD_MUTEX_INITIALIZER SANC_WAIT_MUTEX_INIT
#define pthread_mutex_lock sanc_wait_lock
#define pthread_mutex_unlock sanc_wait_unlock
static inline int pthread_mutex_init(pthread_mutex_t *lock, const void *attr) {
    (void)attr; return sanc_wait_mutex_init(lock);
}
typedef INIT_ONCE pthread_once_t;
#define PTHREAD_ONCE_INIT INIT_ONCE_STATIC_INIT
static inline BOOL CALLBACK sanc_media_once_callback(PINIT_ONCE once,PVOID context,PVOID *out) {
    (void)once; (void)out; ((void (*)(void))context)(); return TRUE;
}
static inline void pthread_once(pthread_once_t *once,void (*fn)(void)) {
    if (!InitOnceExecuteOnce(once,sanc_media_once_callback,(PVOID)fn,NULL)) abort();
}
typedef struct { INIT_ONCE once; CRITICAL_SECTION lock; } SancMediaRecursiveLock;
#define SANC_MEDIA_RECURSIVE_INIT { INIT_ONCE_STATIC_INIT, {0} }
static inline BOOL CALLBACK sanc_media_recursive_init(PINIT_ONCE once,PVOID context,PVOID *out) {
    (void)once; (void)out; InitializeCriticalSection(&((SancMediaRecursiveLock *)context)->lock); return TRUE;
}
static inline void sanc_media_recursive_lock(SancMediaRecursiveLock *lock) {
    if (!InitOnceExecuteOnce(&lock->once,sanc_media_recursive_init,lock,NULL)) abort();
    EnterCriticalSection(&lock->lock);
}
static inline void sanc_media_recursive_unlock(SancMediaRecursiveLock *lock) { LeaveCriticalSection(&lock->lock); }
static inline uint64_t sanc_media_monotonic_ns(void) {
    LARGE_INTEGER now,freq;
    if (!QueryPerformanceCounter(&now) || !QueryPerformanceFrequency(&freq) || freq.QuadPart<=0) abort();
    uint64_t t=(uint64_t)now.QuadPart, f=(uint64_t)freq.QuadPart;
    return t/f*UINT64_C(1000000000)+(uint64_t)((long double)(t%f)*1000000000.0L/f);
}
typedef struct { void *(*fn)(void *); void *arg; } SancMediaStart;
static inline unsigned __stdcall sanc_media_thread(void *arg) {
    SancMediaStart start=*(SancMediaStart *)arg; free(arg); start.fn(start.arg); return 0;
}
static inline int sanc_media_start_detached(void *(*fn)(void *),void *arg) {
    SancMediaStart *start=malloc(sizeof(*start)); if (!start) return -1;
    start->fn=fn; start->arg=arg;
    uintptr_t thread=_beginthreadex(NULL,0,sanc_media_thread,start,0,NULL);
    if (!thread) { free(start); return -1; }
    CloseHandle((HANDLE)thread); return 0;
}
#endif
