/* PS4 mutex handles; retain the guest layout before the independent host lock. */
#define _GNU_SOURCE
#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef SANC_NATIVE_MUTEX
#include "abi/native_mutex_backend.h"
#include "abi/native_module.h"
#define MUTEX_DEF SANC_MODULE_DEF
#define MUTEX_IMPL(n) sanc_host_mutex_##n
#define MUTEX_ENTRY(n) sanc_guest_mutex_##n
#define SANC_EXPORT(n,count) void sanc_guest_mutex_##n(void);
#include "abi/mutex_exports.inc"
#undef SANC_EXPORT
#else
#include <pthread.h>
#define MUTEX_DEF static ABI
#define MUTEX_IMPL(n) n
#define MUTEX_ENTRY(n) n
#endif
#include <errno.h>
#include <time.h>
typedef struct { int type; } GuestAttr;
typedef struct {
    /* The game's own libc treats the handle as FreeBSD's struct pthread_mutex:
     * after scePthreadMutexInit it sets PMUTEX_FLAG_PRIVATE with
     * `orl $0x100,0x20(%rax)`. Keep that 0x50-byte amd64 layout (struct umutex,
     * then the flags word whose low byte is the type) as guest storage, so the
     * write cannot land in the host mutex or past the allocation. */
    uint8_t guest_lock[0x20];
    uint32_t guest_flags;
    uint8_t guest_tail[0x50 - 0x24];
#ifdef SANC_NATIVE_MUTEX
    SancGuestNativeMutex native;
#else
    pthread_mutex_t native;
#endif
} GuestMutex;
_Static_assert(offsetof(GuestMutex, guest_flags) == 0x20, "guest mutex flag offset");
_Static_assert(offsetof(GuestMutex, native) >= 0x50, "host mutex follows guest storage");
#ifdef SANC_NATIVE_MUTEX
#define COUNT(v) sanc_mutex_count(&(v))
#define READ_COUNT(v) sanc_mutex_read_count(&(v))
#else
#define COUNT(v) (++(v))
#define READ_COUNT(v) (v)
#endif
static size_t created, locks, unlocks;
static int32_t orbis_error(int e) {
    if (!e) return 0;
    unsigned code;
    switch (e) {
    case EPERM: code=1; break;
    case ENOMEM: code=12; break;
    case EBUSY: code=16; break;
    case EINVAL: code=22; break;
    case EAGAIN: code=35; break;
    case EDEADLK: code=11; break;
    default: fprintf(stderr, "STOP: unmapped host pthread error %d\n", e); exit(21);
    }
    return (int32_t)(UINT32_C(0x80020000) | code);
}
MUTEX_DEF int32_t MUTEX_IMPL(attr_init)(GuestAttr **out) {
    if (!out) return orbis_error(EINVAL);
    GuestAttr *attr = malloc(sizeof(*attr));
    if (!attr) return orbis_error(ENOMEM);
    attr->type = 1; *out = attr; return 0;
}
MUTEX_DEF int32_t MUTEX_IMPL(attr_type)(GuestAttr **attr, int type) {
    if (!attr || !*attr || type < 1 || type > 4) return orbis_error(EINVAL);
    (*attr)->type = type; return 0;
}
/* Priority protocols need a PS4 scheduler; the value is validated and recorded only. */
MUTEX_DEF int32_t MUTEX_IMPL(attr_protocol)(GuestAttr **attr, int protocol) {
    if (!attr || !*attr || protocol < 0 || protocol > 2) return orbis_error(EINVAL);
    return 0;
}
MUTEX_DEF int32_t MUTEX_IMPL(attr_destroy)(GuestAttr **attr) {
    if (!attr || !*attr) return orbis_error(EINVAL);
    free(*attr); *attr = NULL; return 0;
}
MUTEX_DEF int32_t MUTEX_IMPL(mutex_init)(GuestMutex **out, GuestAttr **attr, const char *name) {
    (void)name;
    if (!out || (attr && !*attr)) return orbis_error(EINVAL);
    int type = attr ? (*attr)->type : 1;
    if (type < 1 || type > 4) return orbis_error(EINVAL);
    GuestMutex *mutex = calloc(1, sizeof(*mutex));
    if (!mutex) return orbis_error(ENOMEM);
    mutex->guest_flags = (uint32_t)type;
#ifdef SANC_NATIVE_MUTEX
    int e = sanc_guest_mutex_init(&mutex->native,type);
#else
    pthread_mutexattr_t native_attr;
    int e = pthread_mutexattr_init(&native_attr);
    if (e) { free(mutex); return orbis_error(e); }
    int native_type = type == 2 ? PTHREAD_MUTEX_RECURSIVE : type == 3 ? PTHREAD_MUTEX_NORMAL : PTHREAD_MUTEX_ERRORCHECK;
    e = pthread_mutexattr_settype(&native_attr, native_type);
    if (!e) e = pthread_mutex_init(&mutex->native, &native_attr);
    pthread_mutexattr_destroy(&native_attr);
#endif
    if (e) { free(mutex); return orbis_error(e); }
    *out = mutex; COUNT(created); return 0;
}
#ifdef SANC_NATIVE_MUTEX
static SancWaitMutex static_init = SANC_WAIT_MUTEX_INIT;
#define STATIC_LOCK() sanc_wait_lock(&static_init)
#define STATIC_UNLOCK() sanc_wait_unlock(&static_init)
#define PTR_LOAD(p) sanc_mutex_ptr_load((void *volatile *)(p))
#define PTR_STORE(p,v) sanc_mutex_ptr_store((void *volatile *)(p),(v))
#define NATIVE_MUTEX_LOCK(p) sanc_guest_mutex_lock((p),0,NULL)
#define NATIVE_MUTEX_TRY(p) sanc_guest_mutex_lock((p),1,NULL)
#define NATIVE_MUTEX_TIMED(p,t) sanc_guest_mutex_lock((p),0,(t))
#define NATIVE_MUTEX_UNLOCK(p) sanc_guest_mutex_unlock(p)
#define NATIVE_MUTEX_DESTROY(p) sanc_guest_mutex_destroy(p)
#define NATIVE_COND_INIT(p) sanc_guest_cond_init(p)
#define NATIVE_COND_DESTROY(p) sanc_guest_cond_destroy(p)
#define NATIVE_COND_WAIT(p,m) sanc_guest_cond_wait((p),(m),NULL)
#define NATIVE_COND_TIMED(p,m,t) sanc_guest_cond_wait((p),(m),(t))
#define NATIVE_COND_SIGNAL(p) sanc_guest_cond_signal((p),0)
#define NATIVE_COND_BROADCAST(p) sanc_guest_cond_signal((p),1)
#else
static pthread_mutex_t static_init = PTHREAD_MUTEX_INITIALIZER;
#define STATIC_LOCK() pthread_mutex_lock(&static_init)
#define STATIC_UNLOCK() pthread_mutex_unlock(&static_init)
#define PTR_LOAD(p) __atomic_load_n((uintptr_t *)(p), __ATOMIC_ACQUIRE)
#define PTR_STORE(p,v) __atomic_store_n((p),(v),__ATOMIC_RELEASE)
#define NATIVE_MUTEX_LOCK(p) pthread_mutex_lock(p)
#define NATIVE_MUTEX_TRY(p) pthread_mutex_trylock(p)
#define NATIVE_MUTEX_TIMED(p,t) pthread_mutex_timedlock((p),(t))
#define NATIVE_MUTEX_UNLOCK(p) pthread_mutex_unlock(p)
#define NATIVE_MUTEX_DESTROY(p) pthread_mutex_destroy(p)
#define NATIVE_COND_INIT(p) pthread_cond_init((p),NULL)
#define NATIVE_COND_DESTROY(p) pthread_cond_destroy(p)
#define NATIVE_COND_WAIT(p,m) pthread_cond_wait((p),(m))
#define NATIVE_COND_TIMED(p,m,t) pthread_cond_timedwait((p),(m),(t))
#define NATIVE_COND_SIGNAL(p) pthread_cond_signal(p)
#define NATIVE_COND_BROADCAST(p) pthread_cond_broadcast(p)
#endif
/* Statically initialized handles (0/1) are created once, even under contention. */
static int32_t ensure_mutex(GuestMutex **mutex) {
    if (!mutex) return orbis_error(EINVAL);
    uintptr_t value = PTR_LOAD(mutex);
    if (value == 2) return orbis_error(EINVAL);
    if (value >= 2) return 0;
    STATIC_LOCK();
    int32_t e = 0;
    if ((uintptr_t)*mutex < 2) {
        GuestMutex *created_mutex = NULL;
        e = MUTEX_IMPL(mutex_init)(&created_mutex, NULL, NULL);
        if (!e) PTR_STORE(mutex,created_mutex);
    }
    STATIC_UNLOCK();
    return e;
}
MUTEX_DEF int32_t MUTEX_IMPL(mutex_lock)(GuestMutex **mutex) {
    int32_t e = ensure_mutex(mutex);
    if (e) return e;
    e = orbis_error(NATIVE_MUTEX_LOCK(&(*mutex)->native));
    if (!e) COUNT(locks);
    return e;
}
MUTEX_DEF int32_t MUTEX_IMPL(mutex_trylock)(GuestMutex **mutex) {
    int32_t e = ensure_mutex(mutex);
    if (e) return e;
    e = orbis_error(NATIVE_MUTEX_TRY(&(*mutex)->native));
    if (!e) COUNT(locks);
    return e;
}
MUTEX_DEF int32_t MUTEX_IMPL(mutex_unlock)(GuestMutex **mutex) {
    if (!mutex || (uintptr_t)*mutex == 2) return orbis_error(EINVAL);
    if ((uintptr_t)*mutex < 2) return orbis_error(EPERM);
    int32_t e = orbis_error(NATIVE_MUTEX_UNLOCK(&(*mutex)->native));
    if (!e) COUNT(unlocks);
    return e;
}
MUTEX_DEF int32_t MUTEX_IMPL(mutex_destroy)(GuestMutex **mutex) {
    if (!mutex || (uintptr_t)*mutex == 2) return orbis_error(EINVAL);
    if ((uintptr_t)*mutex < 2) return 0;
    int e = NATIVE_MUTEX_DESTROY(&(*mutex)->native);
    if (!e) { free(*mutex); *mutex = (GuestMutex *)(uintptr_t)2; }
    return orbis_error(e);
}
static int deadline_after(struct timespec *end, uint64_t usec) {
#ifdef SANC_NATIVE_MUTEX
    uint64_t now=sanc_wait_now_ns();
    end->tv_sec=(time_t)(now/1000000000); end->tv_nsec=(long)(now%1000000000);
#else
    if (clock_gettime(CLOCK_REALTIME, end)) return errno;
#endif
    uint64_t ns = (uint64_t)end->tv_nsec + (usec % 1000000) * 1000;
    end->tv_sec += (time_t)(usec / 1000000 + ns / 1000000000);
    end->tv_nsec = (long)(ns % 1000000000);
    return 0;
}
static int32_t timed_error(int e) { return e == ETIMEDOUT ? (int32_t)UINT32_C(0x8002003c) : orbis_error(e); }
MUTEX_DEF int32_t MUTEX_IMPL(mutex_timedlock)(GuestMutex **mutex, uint32_t usec) {
    int32_t e = ensure_mutex(mutex);
    if (e) return e;
    struct timespec end;
    if (deadline_after(&end, usec)) return orbis_error(EINVAL);
    e = timed_error(NATIVE_MUTEX_TIMED(&(*mutex)->native, &end));
    if (!e) COUNT(locks);
    return e;
}
/* Condition variables: opaque handles over host pthread_cond (CLOCK_REALTIME,
 * like FreeBSD's default), sharing the host mutex behind GuestMutex. */
typedef struct {
#ifdef SANC_NATIVE_MUTEX
    SancGuestNativeCond native;
#else
    pthread_cond_t native;
#endif
} GuestCond;
static size_t conds, waits, wakeups;
MUTEX_DEF int32_t MUTEX_IMPL(cond_init)(GuestCond **out, void **attr, const char *name) {
    (void)attr; (void)name;
    if (!out) return orbis_error(EINVAL);
    GuestCond *c = malloc(sizeof(*c));
    if (!c) return orbis_error(ENOMEM);
    int e = NATIVE_COND_INIT(&c->native);
    if (e) { free(c); return orbis_error(e); }
    *out = c; COUNT(conds); return 0;
}
static int32_t ensure_cond(GuestCond **cond) {
    if (!cond) return orbis_error(EINVAL);
    if (PTR_LOAD(cond) >= 2) return 0;
    STATIC_LOCK();
    int32_t e = 0;
    if ((uintptr_t)*cond < 2) {
        GuestCond *c = NULL;
        e = MUTEX_IMPL(cond_init)(&c, NULL, NULL);
        if (!e) PTR_STORE(cond,c);
    }
    STATIC_UNLOCK();
    return e;
}
MUTEX_DEF int32_t MUTEX_IMPL(cond_destroy)(GuestCond **cond) {
    if (!cond) return orbis_error(EINVAL);
    if ((uintptr_t)*cond < 2) return 0;
    int e = NATIVE_COND_DESTROY(&(*cond)->native);
    if (!e) { free(*cond); *cond = NULL; }
    return orbis_error(e);
}
MUTEX_DEF int32_t MUTEX_IMPL(cond_wait)(GuestCond **cond, GuestMutex **mutex) {
    int32_t e = ensure_cond(cond);
    if (e) return e;
    if (!mutex || (uintptr_t)*mutex < 3) return orbis_error(EINVAL);
    COUNT(waits);
    return orbis_error(NATIVE_COND_WAIT(&(*cond)->native, &(*mutex)->native));
}
static int32_t cond_wait_until(GuestCond **cond, GuestMutex **mutex, const struct timespec *end) {
    int32_t e = ensure_cond(cond);
    if (e) return e;
    if (!mutex || (uintptr_t)*mutex < 3 || !end) return orbis_error(EINVAL);
    COUNT(waits);
    return timed_error(NATIVE_COND_TIMED(&(*cond)->native, &(*mutex)->native, end));
}
MUTEX_DEF int32_t MUTEX_IMPL(cond_timedwait)(GuestCond **cond, GuestMutex **mutex, uint32_t usec) {
    struct timespec end;
    if (deadline_after(&end, usec)) return orbis_error(EINVAL);
    return cond_wait_until(cond, mutex, &end);
}
MUTEX_DEF int32_t MUTEX_IMPL(cond_signal)(GuestCond **cond) {
    int32_t e = ensure_cond(cond);
    if (e) return e;
    COUNT(wakeups); return orbis_error(NATIVE_COND_SIGNAL(&(*cond)->native));
}
MUTEX_DEF int32_t MUTEX_IMPL(cond_broadcast)(GuestCond **cond) {
    int32_t e = ensure_cond(cond);
    if (e) return e;
    COUNT(wakeups); return orbis_error(NATIVE_COND_BROADCAST(&(*cond)->native));
}
/* PS4 struct timespec is {int64 sec, int64 nsec}, identical to Linux x86-64. */
typedef struct { int64_t sec, nsec; } GuestTimespec;
MUTEX_DEF int32_t MUTEX_IMPL(cond_abs_timedwait)(GuestCond **cond, GuestMutex **mutex, const GuestTimespec *abs) {
    if (!abs || abs->nsec < 0 || abs->nsec >= 1000000000) return orbis_error(EINVAL);
    struct timespec end = {.tv_sec = (time_t)abs->sec, .tv_nsec = (long)abs->nsec};
    return cond_wait_until(cond, mutex, &end);
}
/* POSIX pthread APIs return positive guest errno values, unlike scePthread. */
static int32_t posix_result(int32_t result) { return result ? (int32_t)((uint32_t)result & 0xffff) : 0; }
MUTEX_DEF int32_t MUTEX_IMPL(posix_attr_init)(GuestAttr **out) { return posix_result(MUTEX_IMPL(attr_init)(out)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_attr_type)(GuestAttr **attr,int type) { return posix_result(MUTEX_IMPL(attr_type)(attr,type)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_attr_destroy)(GuestAttr **attr) { return posix_result(MUTEX_IMPL(attr_destroy)(attr)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_init)(GuestMutex **out,GuestAttr **attr) { return posix_result(MUTEX_IMPL(mutex_init)(out,attr,NULL)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_destroy)(GuestMutex **m) { return posix_result(MUTEX_IMPL(mutex_destroy)(m)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_lock)(GuestMutex **m) { return posix_result(MUTEX_IMPL(mutex_lock)(m)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_trylock)(GuestMutex **m) { return posix_result(MUTEX_IMPL(mutex_trylock)(m)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_unlock)(GuestMutex **m) { return posix_result(MUTEX_IMPL(mutex_unlock)(m)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_init)(GuestCond **c, void **a) { return posix_result(MUTEX_IMPL(cond_init)(c, a, NULL)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_destroy)(GuestCond **c) { return posix_result(MUTEX_IMPL(cond_destroy)(c)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_wait)(GuestCond **c, GuestMutex **m) { return posix_result(MUTEX_IMPL(cond_wait)(c, m)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_timedwait)(GuestCond **c, GuestMutex **m, const GuestTimespec *t) { return posix_result(MUTEX_IMPL(cond_abs_timedwait)(c, m, t)); }
/* NATIVE_MUTEX_TIMED(mutex, absolute CLOCK_REALTIME deadline): errno values. */
MUTEX_DEF int32_t MUTEX_IMPL(posix_mutex_timedlock)(GuestMutex **m, const GuestTimespec *abs) {
    int32_t e = ensure_mutex(m);
    if (e) return posix_result(e);
#ifdef SANC_NATIVE_MUTEX
    if (!abs || abs->nsec<0 || abs->nsec>=1000000000) return 22;
#else
    if (!abs) return EINVAL;
#endif
    const struct timespec end = {(time_t)abs->sec, (long)abs->nsec};
    const int r = NATIVE_MUTEX_TIMED(&(*m)->native, &end);
    if (!r) COUNT(locks);
#ifdef SANC_NATIVE_MUTEX
    return posix_result(timed_error(r));
#else
    return r;
#endif
}
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_signal)(GuestCond **c) { return posix_result(MUTEX_IMPL(cond_signal)(c)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_cond_broadcast)(GuestCond **c) { return posix_result(MUTEX_IMPL(cond_broadcast)(c)); }
MUTEX_DEF int32_t MUTEX_IMPL(condattr_init)(void **attr) {
    if (!attr) return (int32_t)0x80020016; /* EINVAL */
    *attr=calloc(1,16);
    return *attr ? 0 : (int32_t)0x8002000C; /* ENOMEM */
}
MUTEX_DEF int32_t MUTEX_IMPL(condattr_destroy)(void **attr) {
    if (!attr || !*attr) return (int32_t)0x80020016;
    free(*attr); *attr=NULL; return 0;
}
MUTEX_DEF int32_t MUTEX_IMPL(posix_condattr_init)(void **attr) { return posix_result(MUTEX_IMPL(condattr_init)(attr)); }
MUTEX_DEF int32_t MUTEX_IMPL(posix_condattr_destroy)(void **attr) { return posix_result(MUTEX_IMPL(condattr_destroy)(attr)); }
uintptr_t runtime_mutex_resolve(const char *name) {
    if (!strcmp(name,"mKoTx03HRWA#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_condattr_init);
    if (!strcmp(name,"dJcuQVn6-Iw#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_condattr_destroy);
    if (!strcmp(name,"m5-2bsNfv7s#libkernel")) return (uintptr_t)MUTEX_ENTRY(condattr_init);
    if (!strcmp(name,"waPcxYiR3WA#libkernel")) return (uintptr_t)MUTEX_ENTRY(condattr_destroy);
    if (!strcmp(name,"0TyVk4MSLt0#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_init);
    if (!strcmp(name,"RXXqi4CtF8w#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_destroy);
    if (!strcmp(name,"Op8TBGY5KHg#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_wait);
    if (!strcmp(name,"27bAgiJmOh0#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_timedwait);
    if (!strcmp(name,"2MOy+rUfuhQ#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_signal);
    if (!strcmp(name,"mkx2fVhNMsg#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_cond_broadcast);
    if (!strcmp(name,"2Tb92quprl0#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_init);
    if (!strcmp(name,"g+PZd2hiacg#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_destroy);
    if (!strcmp(name,"WKAXJ4XBPQ4#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_wait);
    if (!strcmp(name,"BmMjYxmew1w#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_timedwait);
    if (!strcmp(name,"kDh-NfxgMtE#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_signal);
    if (!strcmp(name,"JGgj7Uvrl+A#libkernel")) return (uintptr_t)MUTEX_ENTRY(cond_broadcast);
    if (!strcmp(name,"IafI2PxcPnQ#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_timedlock);
    if (!strcmp(name,"dQHWEsJtoE4#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_attr_init);
    if (!strcmp(name,"mDmgMOGVUqg#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_attr_type);
    if (!strcmp(name,"HF7lK46xzjY#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_attr_destroy);
    if (!strcmp(name,"ttHNfU+qDBU#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_init);
    if (!strcmp(name,"ltCfaGr2JGE#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_destroy);
    if (!strcmp(name,"7H0iTOciTLo#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_lock);
    if (!strcmp(name,"Io9+nTKXZtA#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_timedlock);
    if (!strcmp(name,"K-jXhbt2gn4#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_trylock);
    if (!strcmp(name,"2Z+PpY6CaJg#libkernel")) return (uintptr_t)MUTEX_ENTRY(posix_mutex_unlock);
    if (!strcmp(name, "F8bUHwAG284#libkernel")) return (uintptr_t)MUTEX_ENTRY(attr_init);
    if (!strcmp(name, "iMp8QpE+XO4#libkernel")) return (uintptr_t)MUTEX_ENTRY(attr_type);
    if (!strcmp(name, "smWEktiyyG0#libkernel")) return (uintptr_t)MUTEX_ENTRY(attr_destroy);
    if (!strcmp(name, "1FGvU0i9saQ#libkernel")) return (uintptr_t)MUTEX_ENTRY(attr_protocol);
    if (!strcmp(name, "cmo1RIYva9o#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_init);
    if (!strcmp(name, "9UK1vLZQft4#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_lock);
    if (!strcmp(name, "upoVrzMHFeE#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_trylock);
    if (!strcmp(name, "tn3VlD0hG60#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_unlock);
    if (!strcmp(name, "2Of0f+3mhhE#libkernel")) return (uintptr_t)MUTEX_ENTRY(mutex_destroy);
    return 0;
}
void runtime_mutex_report(void) {
    printf("Runtime: mutexes created=%zu, locks=%zu, unlocks=%zu\n", READ_COUNT(created), READ_COUNT(locks), READ_COUNT(unlocks));
    printf("Runtime: condition variables created=%zu, waits=%zu, wakeups=%zu\n", READ_COUNT(conds), READ_COUNT(waits), READ_COUNT(wakeups));
}

