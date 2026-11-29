/* libkernel/libScePosix process services: clocks, sleeping, errno mapping,
 * pthread once/keys, signal bookkeeping and a narrow sysctl. Guest values
 * use FreeBSD numbering; host errno values never reach the guest directly. */
#define _GNU_SOURCE
#include "runtime.h"
#ifdef SANC_NATIVE_KERNEL
#include "abi/native_module.h"
#include "abi/native_guest_call.h"
#include "abi/native_wait.h"
#define KERNEL_DEF SANC_MODULE_DEF
#define KERNEL_IMPL(n) sanc_host_kernel_##n
#define KERNEL_ENTRY(n) sanc_guest_kernel_##n
#define SANC_EXPORT(n, count) void sanc_guest_kernel_##n(void);
#include "abi/kernel_exports.inc"
#undef SANC_EXPORT
#if defined(_MSC_VER) && !defined(__clang__)
#define KERNEL_NORETURN __declspec(noreturn)
#define KERNEL_TLS __declspec(thread)
#else
#define KERNEL_NORETURN __attribute__((noreturn))
#define KERNEL_TLS _Thread_local
#endif
#else
#define KERNEL_DEF static ABI
#define KERNEL_IMPL(n) n
#define KERNEL_ENTRY(n) n
#define KERNEL_NORETURN __attribute__((noreturn))
#define KERNEL_TLS _Thread_local
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#if defined(SANC_NATIVE_KERNEL) && defined(_WIN32)
#include <windows.h>
#include <intrin.h>
#include <process.h>
#define NATIVE_WIN_KERNEL 1
#else
#include <pthread.h>
#include <sched.h>
#endif
#include <time.h>
#ifndef NATIVE_WIN_KERNEL
#include <unistd.h>
#include <sys/time.h>
#include <x86intrin.h>
#endif
#ifndef _WIN32
#include <sys/random.h>
#include <sys/resource.h>
#endif
#define ERR(n) ((int32_t)(UINT32_C(0x80020000)|(n)))
#define PAGE 16384

typedef struct { int64_t sec, nsec; } GuestTimespec;
typedef struct { int64_t sec, usec; } GuestTimeval;

int32_t runtime_guest_errno(int e) {
    switch (e) {
    case 0: return 0;
    case EPERM: return 1; case ENOENT: return 2; case ESRCH: return 3; case EINTR: return 4;
    case EIO: return 5; case ENXIO: return 6; case E2BIG: return 7; case ENOEXEC: return 8;
    case EBADF: return 9; case ECHILD: return 10; case EDEADLK: return 11; case ENOMEM: return 12;
    case EACCES: return 13; case EFAULT: return 14; case EBUSY: return 16; case EEXIST: return 17;
    case EXDEV: return 18; case ENODEV: return 19; case ENOTDIR: return 20; case EISDIR: return 21;
    case EINVAL: return 22; case ENFILE: return 23; case EMFILE: return 24; case ENOTTY: return 25;
    case EFBIG: return 27; case ENOSPC: return 28; case ESPIPE: return 29; case EROFS: return 30;
    case EMLINK: return 31; case EPIPE: return 32; case ERANGE: return 34; case EAGAIN: return 35;
    case ENAMETOOLONG: return 63; case ENOTEMPTY: return 66; case ETIMEDOUT: return 60;
    case ELOOP: return 62; case ENOSYS: return 78; case EOVERFLOW: return 84; case ECANCELED: return 85;
    default: return 5; /* EIO: unmapped host error */
    }
}
static int32_t fail_posix(int e) { *runtime_errno()=runtime_guest_errno(e); return -1; }

/* ---- clocks and sleeping ---- */
static struct timespec process_start;
#ifdef NATIVE_WIN_KERNEL
/* The native clock IDs are internal only; guest IDs are translated below. */
typedef int clockid_t;
enum { CLOCK_REALTIME=0, CLOCK_MONOTONIC=1, CLOCK_THREAD_CPUTIME_ID=2, CLOCK_PROCESS_CPUTIME_ID=3 };
static INIT_ONCE qpc_once=INIT_ONCE_STATIC_INIT;
static LARGE_INTEGER qpc_frequency;
static BOOL CALLBACK init_qpc(PINIT_ONCE once,PVOID param,PVOID *context) {
    (void)once; (void)param; (void)context;
    return QueryPerformanceFrequency(&qpc_frequency) && qpc_frequency.QuadPart>0;
}
static int native_clock_gettime(clockid_t clock,struct timespec *out) {
    uint64_t ticks;
    if (clock==CLOCK_MONOTONIC) {
        LARGE_INTEGER value;
        if (!InitOnceExecuteOnce(&qpc_once,init_qpc,NULL,NULL) || !QueryPerformanceCounter(&value)) { errno=EIO; return -1; }
        uint64_t freq=(uint64_t)qpc_frequency.QuadPart;
        ticks=(uint64_t)value.QuadPart;
        out->tv_sec=(time_t)(ticks/freq);
        out->tv_nsec=(long)((double)(ticks%freq)*1e9/(double)freq);
        return 0;
    }
    if (clock==CLOCK_REALTIME) {
        FILETIME ft; GetSystemTimePreciseAsFileTime(&ft);
        ticks=(((uint64_t)ft.dwHighDateTime<<32)|ft.dwLowDateTime)-UINT64_C(116444736000000000);
    } else {
        int64_t user=0,kernel=0;
        if (compat_cpu_times(clock==CLOCK_THREAD_CPUTIME_ID,&user,&kernel)) { errno=EIO; return -1; }
        ticks=(uint64_t)(user+kernel)*10;
    }
    out->tv_sec=(time_t)(ticks/10000000); out->tv_nsec=(long)(ticks%10000000)*100; return 0;
}
static int native_clock_getres(clockid_t clock,struct timespec *out) {
    out->tv_sec=0; out->tv_nsec=100;
    if (clock==CLOCK_MONOTONIC) {
        if (!InitOnceExecuteOnce(&qpc_once,init_qpc,NULL,NULL)) { errno=EIO; return -1; }
        uint64_t f=(uint64_t)qpc_frequency.QuadPart;
        out->tv_nsec=(long)((UINT64_C(1000000000)+f-1)/f);
    }
    return 0;
}
#define clock_gettime native_clock_gettime
#define clock_getres native_clock_getres
#define sched_yield() SwitchToThread()
static INIT_ONCE start_once=INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK remember_start(PINIT_ONCE once,PVOID param,PVOID *context) {
    (void)once; (void)param; (void)context;
    return clock_gettime(CLOCK_MONOTONIC,&process_start)==0;
}
static void ensure_start(void) {
    if (!InitOnceExecuteOnce(&start_once,remember_start,NULL,NULL)) { fputs("STOP: native monotonic clock initialization failed\n",stderr); exit(21); }
}
/* Match upstream constructor timing when linked into the executable. */
static void kernel_crt_start(void) { ensure_start(); }
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (*const sanc_kernel_crt_initializer)(void)=kernel_crt_start;
#else
__attribute__((constructor)) static void remember_start(void) { clock_gettime(CLOCK_MONOTONIC,&process_start); }
static void ensure_start(void) {}
#endif
static int host_clock(uint32_t id,clockid_t *out) {
    switch (id) {
    case 0: case 9: case 10: *out=CLOCK_REALTIME; return 1;            /* REALTIME(_PRECISE/_FAST) */
    case 4: case 11: case 12: case 5: case 7: case 8: *out=CLOCK_MONOTONIC; return 1; /* MONOTONIC/UPTIME */
    case 13: *out=CLOCK_REALTIME_COARSE; return 1;                    /* SECOND */
    case 14: *out=CLOCK_THREAD_CPUTIME_ID; return 1;
    case 2: case 15: *out=CLOCK_PROCESS_CPUTIME_ID; return 1;         /* PROF/PROCTIME */
    case 16: case 17: case 18: case 19: *out=CLOCK_MONOTONIC; return 1; /* PS4 network clocks */
    default: return 0;
    }
}
static int clock_read(uint32_t id,GuestTimespec *ts) {
    clockid_t host;
    if (!ts || !host_clock(id,&host)) return EINVAL;
    struct timespec t;
    if (clock_gettime(host,&t)) return errno;
    if (id==13) t.tv_nsec=0;
    ts->sec=t.tv_sec; ts->nsec=t.tv_nsec; return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(kernel_clock_gettime)(uint32_t id,GuestTimespec *ts) {
    int e=clock_read(id,ts); return e ? ERR(runtime_guest_errno(e)) : 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(posix_clock_gettime)(uint32_t id,GuestTimespec *ts) {
    int e=clock_read(id,ts); return e ? fail_posix(e) : 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(posix_clock_getres)(uint32_t id,GuestTimespec *ts) {
    clockid_t host; struct timespec t;
    if (!host_clock(id,&host)) return fail_posix(EINVAL);
    if (clock_getres(host,&t)) return fail_posix(errno);
    if (ts) { ts->sec=t.tv_sec; ts->nsec=t.tv_nsec; }
    return 0;
}
KERNEL_DEF uint64_t KERNEL_IMPL(process_time)(void) {
    ensure_start();
    struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)(t.tv_sec-process_start.tv_sec)*1000000+(uint64_t)((t.tv_nsec-process_start.tv_nsec)/1000);
}
KERNEL_DEF uint64_t KERNEL_IMPL(process_time_counter)(void) {
    ensure_start();
    struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint64_t)(t.tv_sec-process_start.tv_sec)*1000000000+(uint64_t)(t.tv_nsec-process_start.tv_nsec);
}
KERNEL_DEF uint64_t KERNEL_IMPL(process_time_frequency)(void) { return 1000000000; }
/* The guest's TSC is the host's, as on the PS4: WipEout also runs rdtsc inline (125 places) and
 * divides by sceKernelGetTscFrequency, so a made-up 1 GHz ran its clocks 2.4x fast on a 2.4 GHz
 * TSC. The frequency is measured once against the monotonic clock (50 ms). Hosts whose TSC
 * differs per core (a Xeon E5-2680 v4, #42) make threads that move cores see time jump. */
static uint64_t tsc_hz;
#ifdef SANC_NATIVE_KERNEL
static SancWaitMutex tsc_lock=SANC_WAIT_MUTEX_INIT;
#endif
/* Lazy init: the probe modes (--cpu-features, --gamepad, --vulkan-only) never read the TSC, so
 * their output stays one line. The game calls sceKernelGetTscFrequency and sceKernelReadTsc, so
 * the first game call triggers the 50 ms measurement and the print. */
static void measure_tsc(void) {
    if (tsc_hz) return;
    struct timespec a,b;
    clock_gettime(CLOCK_MONOTONIC,&a);
    const uint64_t t0=__rdtsc();
    int64_t ns;
    do {
        clock_gettime(CLOCK_MONOTONIC,&b);
        ns=(int64_t)(b.tv_sec-a.tv_sec)*1000000000+(b.tv_nsec-a.tv_nsec);
    } while (ns<50000000);
#ifdef NATIVE_WIN_KERNEL
    tsc_hz=(uint64_t)((double)(__rdtsc()-t0)*1e9/(double)ns);
#else
    tsc_hz=(uint64_t)((unsigned __int128)(__rdtsc()-t0)*1000000000/(uint64_t)ns);
#endif
    printf("Runtime: TSC %.4f GHz\n",(double)tsc_hz/1e9);
}
KERNEL_DEF uint64_t KERNEL_IMPL(read_tsc)(void) { return __rdtsc(); }
/* SANCTUARY_TSC_SCALE=<n> reports n times the TSC rate: the game's clock runs 1/n, so a 60 FPS run
 * steps the game like n*60 FPS (finds high frame rate bugs on a slow or busy GPU). */
KERNEL_DEF uint64_t KERNEL_IMPL(tsc_frequency)(void) {
#ifdef SANC_NATIVE_KERNEL
    sanc_wait_lock(&tsc_lock);
#endif
    measure_tsc();
    static uint64_t scale;
    if (!scale) { const char *v=getenv("SANCTUARY_TSC_SCALE"); scale=v ? strtoull(v,NULL,10) : 1; if (!scale) scale=1; }
    uint64_t result=tsc_hz*scale;
#ifdef SANC_NATIVE_KERNEL
    sanc_wait_unlock(&tsc_lock);
#endif
    return result;
}
/* Shared with the GPU library so flip/label timestamps use the guest's clock. */
uint64_t runtime_process_time_us(void) { return KERNEL_IMPL(process_time)(); }
uint64_t runtime_process_time_counter(void) { return KERNEL_IMPL(process_time_counter)(); }
uint64_t runtime_tsc_frequency(void) { return KERNEL_IMPL(tsc_frequency)(); }
uint64_t runtime_read_tsc(void) { return KERNEL_IMPL(read_tsc)(); }
static int sleep_ns(uint64_t ns) {
#ifdef _WIN32
    compat_sleep_ns(ns);
#else
    struct timespec t={.tv_sec=(time_t)(ns/1000000000),.tv_nsec=(long)(ns%1000000000)};
    while (nanosleep(&t,&t)) if (errno!=EINTR) return errno;
#endif
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(kernel_usleep)(uint32_t usec) { sleep_ns((uint64_t)usec*1000); return 0; }
KERNEL_DEF int32_t KERNEL_IMPL(posix_usleep)(uint32_t usec) { sleep_ns((uint64_t)usec*1000); return 0; }
KERNEL_DEF uint32_t KERNEL_IMPL(posix_sleep)(uint32_t seconds) { sleep_ns((uint64_t)seconds*1000000000); return 0; }
KERNEL_DEF int32_t KERNEL_IMPL(posix_nanosleep)(const GuestTimespec *rq,GuestTimespec *rem) {
    if (!rq || rq->nsec<0 || rq->nsec>=1000000000 || rq->sec<0) return fail_posix(EINVAL);
    sleep_ns((uint64_t)rq->sec*1000000000+(uint64_t)rq->nsec);
    if (rem) { rem->sec=0; rem->nsec=0; }
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(kernel_nanosleep)(const GuestTimespec *rq,GuestTimespec *rem) {
    return KERNEL_IMPL(posix_nanosleep)(rq,rem) ? ERR(*runtime_errno()) : 0;
}
typedef struct { int32_t minuteswest, dsttime; } GuestTimezone;
KERNEL_DEF int32_t KERNEL_IMPL(kernel_gettimezone)(GuestTimezone *tz) {
    if (!tz) return ERR(22);
    time_t now=time(NULL);
#ifdef _WIN32
    tz->minuteswest=(int32_t)(-compat_utc_offset(now)/60); tz->dsttime=0;
#else
    struct tm local; localtime_r(&now,&local);
    tz->minuteswest=(int32_t)(-local.tm_gmtoff/60); tz->dsttime=0;
#endif
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(posix_gettimeofday)(GuestTimeval *tv,GuestTimezone *tz) {
#ifdef NATIVE_WIN_KERNEL
    struct timespec t;
    if (clock_gettime(CLOCK_REALTIME,&t)) return fail_posix(errno);
    if (tv) { tv->sec=t.tv_sec; tv->usec=t.tv_nsec/1000; }
#else
    struct timeval t;
    gettimeofday(&t,NULL);
    if (tv) { tv->sec=t.tv_sec; tv->usec=t.tv_usec; }
#endif
    if (tz) KERNEL_IMPL(kernel_gettimezone)(tz);
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(kernel_gettimeofday)(GuestTimeval *tv) {
    if (!tv) return ERR(22);
    return KERNEL_IMPL(posix_gettimeofday)(tv,NULL);
}
KERNEL_DEF int64_t KERNEL_IMPL(posix_time)(int64_t *out) { int64_t t=(int64_t)time(NULL); if (out) *out=t; return t; }

/* ---- process ---- */
KERNEL_DEF int32_t KERNEL_IMPL(get_pagesize)(void) { return PAGE; }
KERNEL_DEF int32_t KERNEL_IMPL(get_pid)(void) { return 1000; }
KERNEL_DEF int32_t KERNEL_IMPL(yield)(void) { sched_yield(); return 0; }
KERNEL_DEF KERNEL_NORETURN void KERNEL_IMPL(hard_exit)(int status) {
    printf("Runtime: guest requested _exit(%d)\n",status);
    runtime_report();
    fflush(stdout);
    _exit(status);
}
KERNEL_DEF KERNEL_NORETURN void KERNEL_IMPL(raise_exception)(uint32_t code,uint64_t argument) {
    fprintf(stderr,"STOP: guest raised debug exception code=0x%x argument=0x%llx\n",code,(unsigned long long)argument);
    runtime_report();
    exit(23);
}
/* The process was started without arguments other than its own name. */
static const char *guest_argv[]={"eboot.bin",NULL};
KERNEL_DEF int32_t KERNEL_IMPL(get_argc)(void) { return 1; }
KERNEL_DEF const char **KERNEL_IMPL(get_argv)(void) { return guest_argv; }
/* Only the game and its bundled modules exist; nothing was loaded at run time. */
KERNEL_DEF int32_t KERNEL_IMPL(stop_unload_module)(int32_t handle,uint64_t args,const void *argp,uint32_t flags,const void *opt,int32_t *result) {
    (void)args; (void)argp; (void)flags; (void)opt; (void)result;
    printf("Runtime: sceKernelStopUnloadModule(%d): no such module\n",handle);
    return ERR(3); /* ESRCH */
}
KERNEL_DEF int32_t KERNEL_IMPL(module_info_from_addr)(uint64_t address,int32_t flags,void *info) {
    (void)address;
    if (flags>=3) return ERR(22);
    if (!info) return ERR(14);
    return ERR(3); /* ESRCH: the runtime keeps no module records */
}
KERNEL_DEF int32_t KERNEL_IMPL(kernel_mlock)(const void *address,uint64_t size) { (void)address; (void)size; return 0; }
/* libc's C++ exception unwinder. The game does not throw (no __cxa_throw import): unwinding
 * finds no frame data, and resuming a context is a stop, never a silent success. */
KERNEL_DEF int32_t KERNEL_IMPL(elf_phdr_match_addr)(void *info,uint64_t address) { (void)info; (void)address; return 0; }
KERNEL_DEF int32_t KERNEL_IMPL(is_signal_return)(uint64_t pc) { (void)pc; return 0; }
KERNEL_DEF void KERNEL_IMPL(pthread_cxa_finalize)(void *dso) { (void)dso; }
KERNEL_DEF KERNEL_NORETURN void KERNEL_IMPL(unwind_resume)(void) {
    fputs("STOP: guest C++ exception unwinding (sigreturn/__Ux86_64_setcontext) is not supported\n",stderr);
    runtime_report();
    exit(23);
}
KERNEL_DEF int32_t KERNEL_IMPL(print_backtrace)(void) {
    fputs("Runtime: guest requested a backtrace (not available)\n",stderr);
    return 0;
}
typedef struct { uint32_t bits[4]; } GuestSigset;
static KERNEL_TLS GuestSigset signal_mask;
static uintptr_t handlers[128];
KERNEL_DEF uintptr_t KERNEL_IMPL(guest_signal)(int sig,uintptr_t handler) {
    if (sig<=0 || sig>=128) { *runtime_errno()=22; return (uintptr_t)-1; } /* SIG_ERR */
    uintptr_t old=handlers[sig]; handlers[sig]=handler;
    printf("Runtime: guest signal(%d) handler recorded (host signals are not forwarded)\n",sig);
    return old;
}
KERNEL_DEF int32_t KERNEL_IMPL(guest_sigprocmask)(int how,const GuestSigset *set,GuestSigset *old) {
    if (old) *old=signal_mask;
    if (!set) return 0;
    for (int i=0;i<4;++i) {
        if (how==1) signal_mask.bits[i]|=set->bits[i];        /* SIG_BLOCK */
        else if (how==2) signal_mask.bits[i]&=~set->bits[i];  /* SIG_UNBLOCK */
        else if (how==3) signal_mask.bits[i]=set->bits[i];    /* SIG_SETMASK */
        else return fail_posix(EINVAL);
    }
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(guest_sigfillset)(GuestSigset *set) { if (!set) return fail_posix(EINVAL); memset(set,0xff,sizeof(*set)); return 0; }
KERNEL_DEF int32_t KERNEL_IMPL(guest_sigemptyset)(GuestSigset *set) { if (!set) return fail_posix(EINVAL); memset(set,0,sizeof(*set)); return 0; }
typedef struct { GuestTimeval utime, stime; int64_t rest[14]; } GuestRusage;
KERNEL_DEF int32_t KERNEL_IMPL(guest_getrusage)(int who,GuestRusage *out) {
    if (!out || (who!=0 && who!=1)) return fail_posix(EINVAL);
    memset(out,0,sizeof(*out));
#ifdef _WIN32
    int64_t user=0,kernel=0;
    compat_cpu_times(who,&user,&kernel);
    out->utime=(GuestTimeval){user/1000000,user%1000000};
    out->stime=(GuestTimeval){kernel/1000000,kernel%1000000};
#else
    struct rusage r;
    getrusage(who==0 ? RUSAGE_SELF : RUSAGE_THREAD,&r);
    out->utime=(GuestTimeval){r.ru_utime.tv_sec,r.ru_utime.tv_usec};
    out->stime=(GuestTimeval){r.ru_stime.tv_sec,r.ru_stime.tv_usec};
#endif
    return 0;
}
KERNEL_DEF int32_t KERNEL_IMPL(guest_sysctl)(const int32_t *name,uint32_t namelen,void *old,uint64_t *oldlen,const void *new_value,uint64_t newlen) {
    (void)newlen;
    if (!name || namelen<2 || new_value) return fail_posix(EINVAL);
    if (name[0]==1 && name[1]==37) { /* kern.arandom */
        if (!old || !oldlen) return fail_posix(EINVAL);
#ifdef _WIN32
        if (compat_random(old,(size_t)*oldlen)) return fail_posix(EIO);
#else
        if (getrandom(old,(size_t)*oldlen,0)<0) return fail_posix(errno);
#endif
        return 0;
    }
    if (name[0]==6 && (name[1]==7 || name[1]==3)) { /* hw.pagesize / hw.ncpu */
        if (!oldlen) return fail_posix(EINVAL);
        int32_t value=name[1]==7 ? PAGE : 7;
        if (old) { if (*oldlen<4) return fail_posix(ENOMEM); memcpy(old,&value,4); }
        *oldlen=4; return 0;
    }
    fprintf(stderr,"STOP: unsupported sysctl mib");
    for (uint32_t i=0;i<namelen && i<8;++i) fprintf(stderr," %d",name[i]);
    fputc('\n',stderr);
    exit(21);
}

/* ---- pthread_once and thread-specific data ---- */
#ifdef SANC_NATIVE_KERNEL
typedef void *GuestOnceRoutine;
typedef void *KeyDestructor;
#else
typedef void (ABI *GuestOnceRoutine)(void);
typedef void (ABI *KeyDestructor)(void *);
#endif
KERNEL_DEF int32_t KERNEL_IMPL(thread_once)(int32_t *once,GuestOnceRoutine routine) {
    if (!once || !routine) return ERR(22);
    for (;;) {
#ifdef NATIVE_WIN_KERNEL
        int32_t state=InterlockedCompareExchange((volatile LONG *)once,0,0);
#else
        int32_t state=__atomic_load_n(once,__ATOMIC_ACQUIRE);
#endif
        if (state==1) return 0;
#ifdef NATIVE_WIN_KERNEL
        if (state==0 && InterlockedCompareExchange((volatile LONG *)once,2,0)==0) {
#else
        if (state==0 && __atomic_compare_exchange_n(once,&state,2,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
#endif
#ifdef SANC_NATIVE_KERNEL
            sanc_guest_call3((uintptr_t)routine,0,0,0);
#else
            routine();
#endif
#ifdef NATIVE_WIN_KERNEL
            InterlockedExchange((volatile LONG *)once,1);
#else
            __atomic_store_n(once,1,__ATOMIC_RELEASE);
#endif
            return 0;
        }
        sched_yield();
    }
}
KERNEL_DEF int32_t KERNEL_IMPL(posix_once)(int32_t *once,GuestOnceRoutine routine) { return KERNEL_IMPL(thread_once)(once,routine) ? 22 : 0; }
#define KEYS 256
static struct { int used; KeyDestructor destructor; } keys[KEYS];
#ifdef SANC_NATIVE_KERNEL
static SancWaitMutex key_lock=SANC_WAIT_MUTEX_INIT;
#define key_lock_enter sanc_wait_lock
#define key_lock_leave sanc_wait_unlock
#else
static pthread_mutex_t key_lock=PTHREAD_MUTEX_INITIALIZER;
#define key_lock_enter pthread_mutex_lock
#define key_lock_leave pthread_mutex_unlock
#endif
static KERNEL_TLS void *key_values[KEYS];
KERNEL_DEF int32_t KERNEL_IMPL(key_create)(uint32_t *key,KeyDestructor destructor) {
    if (!key) return ERR(22);
    key_lock_enter(&key_lock);
    for (uint32_t i=1;i<KEYS;++i) if (!keys[i].used) {
        keys[i].used=1; keys[i].destructor=destructor;
        key_lock_leave(&key_lock);
        *key=i; return 0;
    }
    key_lock_leave(&key_lock);
    return ERR(35);
}
KERNEL_DEF int32_t KERNEL_IMPL(key_delete)(uint32_t key) {
    if (!key || key>=KEYS) return ERR(22);
    key_lock_enter(&key_lock);
    int32_t r=keys[key].used ? 0 : ERR(22);
    keys[key].used=0; keys[key].destructor=NULL;
    key_lock_leave(&key_lock);
    return r;
}
KERNEL_DEF int32_t KERNEL_IMPL(key_set)(uint32_t key,void *value) {
    if (!key || key>=KEYS) return ERR(22);
    key_lock_enter(&key_lock);
    int used=keys[key].used;
    key_lock_leave(&key_lock);
    if (!used) return ERR(22);
    key_values[key]=value; return 0;
}
KERNEL_DEF void *KERNEL_IMPL(key_get)(uint32_t key) { return key && key<KEYS ? key_values[key] : NULL; }
void runtime_thread_keys_cleanup(void) {
    for (int round=0;round<4;++round) {
        int any=0;
        for (uint32_t i=1;i<KEYS;++i) {
            void *value=key_values[i];
            if (!value) continue;
            key_lock_enter(&key_lock);
            KeyDestructor destructor=keys[i].used ? keys[i].destructor : NULL;
            key_lock_leave(&key_lock);
            if (!destructor) continue;
            key_values[i]=NULL; any=1;
#ifdef SANC_NATIVE_KERNEL
            sanc_guest_call3((uintptr_t)destructor,(uintptr_t)value,0,0);
#else
            destructor(value);
#endif
        }
        if (!any) break;
    }
}
KERNEL_DEF int32_t KERNEL_IMPL(posix_key_create)(uint32_t *k,KeyDestructor d) { int32_t r=KERNEL_IMPL(key_create)(k,d); return r ? r&0xffff : 0; }
KERNEL_DEF int32_t KERNEL_IMPL(posix_key_delete)(uint32_t k) { int32_t r=KERNEL_IMPL(key_delete)(k); return r ? r&0xffff : 0; }
KERNEL_DEF int32_t KERNEL_IMPL(posix_key_set)(uint32_t k,void *v) { int32_t r=KERNEL_IMPL(key_set)(k,v); return r ? r&0xffff : 0; }

static const RuntimeExport exports[]={
    {"sceKernelClockGettime",KERNEL_ENTRY(kernel_clock_gettime)}, {"clock_gettime",KERNEL_ENTRY(posix_clock_gettime)},
    {"clock_getres",KERNEL_ENTRY(posix_clock_getres)},
    {"sceKernelGetProcessTime",KERNEL_ENTRY(process_time)}, {"sceKernelGetProcessTimeCounter",KERNEL_ENTRY(process_time_counter)},
    {"sceKernelGetProcessTimeCounterFrequency",KERNEL_ENTRY(process_time_frequency)},
    {"sceKernelReadTsc",KERNEL_ENTRY(read_tsc)}, {"sceKernelGetTscFrequency",KERNEL_ENTRY(tsc_frequency)},
    {"sceKernelUsleep",KERNEL_ENTRY(kernel_usleep)}, {"usleep",KERNEL_ENTRY(posix_usleep)}, {"sleep",KERNEL_ENTRY(posix_sleep)},
    {"nanosleep",KERNEL_ENTRY(posix_nanosleep)}, {"sceKernelNanosleep",KERNEL_ENTRY(kernel_nanosleep)},
    {"sceKernelGettimezone",KERNEL_ENTRY(kernel_gettimezone)}, {"gettimeofday",KERNEL_ENTRY(posix_gettimeofday)},
    {"sceKernelGettimeofday",KERNEL_ENTRY(kernel_gettimeofday)},
    {"time",KERNEL_ENTRY(posix_time)},
    {"getpagesize",KERNEL_ENTRY(get_pagesize)}, {"getpid",KERNEL_ENTRY(get_pid)}, {"sched_yield",KERNEL_ENTRY(yield)},
    {"_exit",KERNEL_ENTRY(hard_exit)},
    {"sceKernelDebugRaiseException",KERNEL_ENTRY(raise_exception)},
    {"sceKernelDebugRaiseExceptionOnReleaseMode",KERNEL_ENTRY(raise_exception)},
    {"sceKernelPrintBacktraceWithModuleInfo",KERNEL_ENTRY(print_backtrace)},
    {"getargc",KERNEL_ENTRY(get_argc)}, {"getargv",KERNEL_ENTRY(get_argv)}, {"sceKernelStopUnloadModule",KERNEL_ENTRY(stop_unload_module)},
    {"sceKernelGetModuleInfoFromAddr",KERNEL_ENTRY(module_info_from_addr)}, {"sceKernelMlock",KERNEL_ENTRY(kernel_mlock)},
    {"__elf_phdr_match_addr",KERNEL_ENTRY(elf_phdr_match_addr)}, {"_is_signal_return",KERNEL_ENTRY(is_signal_return)},
    {"__pthread_cxa_finalize",KERNEL_ENTRY(pthread_cxa_finalize)}, {"sigreturn",KERNEL_ENTRY(unwind_resume)},
    {"__Ux86_64_setcontext",KERNEL_ENTRY(unwind_resume)},
    {"signal",KERNEL_ENTRY(guest_signal)}, {"sigprocmask",KERNEL_ENTRY(guest_sigprocmask)}, {"_sigprocmask",KERNEL_ENTRY(guest_sigprocmask)},
    {"sigfillset",KERNEL_ENTRY(guest_sigfillset)}, {"sigemptyset",KERNEL_ENTRY(guest_sigemptyset)},
    {"getrusage",KERNEL_ENTRY(guest_getrusage)}, {"sysctl",KERNEL_ENTRY(guest_sysctl)},
    {"scePthreadOnce",KERNEL_ENTRY(thread_once)}, {"pthread_once",KERNEL_ENTRY(posix_once)},
    {"scePthreadKeyCreate",KERNEL_ENTRY(key_create)}, {"scePthreadKeyDelete",KERNEL_ENTRY(key_delete)},
    {"scePthreadSetspecific",KERNEL_ENTRY(key_set)}, {"scePthreadGetspecific",KERNEL_ENTRY(key_get)},
    {"pthread_key_create",KERNEL_ENTRY(posix_key_create)}, {"pthread_key_delete",KERNEL_ENTRY(posix_key_delete)},
    {"pthread_setspecific",KERNEL_ENTRY(posix_key_set)}, {"pthread_getspecific",KERNEL_ENTRY(key_get)},
};
#ifdef SANC_NATIVE_KERNEL
#include "abi/import_symbols.h"
uintptr_t runtime_kernel_resolve(const char *name) {
    const char *symbol=sanc_import_symbol(name);
    if (!symbol) return 0;
    for (size_t i=0;i<sizeof(exports)/sizeof(*exports);++i)
        if (!strcmp(symbol,exports[i].name)) return (uintptr_t)exports[i].function;
    return 0;
}
#else
uintptr_t runtime_kernel_resolve(const char *name) { return RUNTIME_LOOKUP(exports,name); }
#endif
