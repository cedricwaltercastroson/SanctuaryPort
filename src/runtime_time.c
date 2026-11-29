/* Explicit guest timeval layout; host pointers never escape this boundary. */
#define _DEFAULT_SOURCE
#if defined(SANC_NATIVE_CLOCK_SLICE)
#include "abi/native_clock_contract.h"
#define TIME_DEF RTC_DEF
#define TIME_IMPL sanc_host_gettimeofday
#else
#include "runtime.h"
#define TIME_DEF static ABI
#define TIME_IMPL guest_gettimeofday
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if !defined(SANC_NATIVE_CLOCK_SLICE) || !defined(_WIN32)
#include <sys/time.h>
#endif
typedef struct { int64_t seconds, microseconds; } GuestTimeval;
typedef struct { int32_t minuteswest, dsttime; } GuestTimezone;
TIME_DEF int TIME_IMPL(GuestTimeval *value,GuestTimezone *zone) {
#if defined(SANC_NATIVE_CLOCK_SLICE) && defined(_WIN32)
    uint64_t us=sanc_clock_unix_us();
    if (zone) { zone->minuteswest=(int32_t)(-compat_utc_offset((time_t)(us/1000000))/60); zone->dsttime=0; }
    if (value) { value->seconds=(int64_t)(us/1000000); value->microseconds=(int64_t)(us%1000000); }
#else
    struct timeval t;
#ifdef _WIN32
    if (gettimeofday(&t,NULL)) { perror("STOP: host gettimeofday failed"); exit(21); }
    if (zone) { zone->minuteswest=(int32_t)(-compat_utc_offset((time_t)t.tv_sec)/60); zone->dsttime=0; }
#else
    struct timezone z;
    if (gettimeofday(&t,&z)) {
        /* Guest errno/TLS failure path is not implemented yet. */
        perror("STOP: host gettimeofday failed"); exit(21);
    }
    if (zone) { zone->minuteswest=z.tz_minuteswest; zone->dsttime=z.tz_dsttime; }
#endif
    if (value) { value->seconds=t.tv_sec; value->microseconds=t.tv_usec; }
#endif
    return 0;
}
#if defined(SANC_NATIVE_CLOCK_SLICE)
extern "C" uintptr_t sanc_native_time_resolve(const char *name) {
    return name && !strcmp(name,"n88vx3C5nW8#libkernel") ? (uintptr_t)sanc_guest_gettimeofday : 0;
}
#ifdef SANC_NATIVE_PRODUCTION_CLOCK
extern "C" uintptr_t runtime_time_resolve(const char *name) { return sanc_native_time_resolve(name); }
#endif
#else
uintptr_t runtime_time_resolve(const char *name) {
    if (!strcmp(name,"n88vx3C5nW8#libkernel")) return (uintptr_t)guest_gettimeofday;
    return 0;
}

#endif
#undef TIME_DEF
#undef TIME_IMPL
