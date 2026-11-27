// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_CLOCK_CONTRACT_H
#define SANC_NATIVE_CLOCK_CONTRACT_H
#include <stdint.h>
#include <stddef.h>
#include <time.h>
#if defined(_WIN32)
#include <windows.h>
#include "../compat_win.h"
#define RTC_DEF extern "C"
#elif defined(__clang__) && defined(__x86_64__)
#define RTC_DEF extern "C" __attribute__((ms_abi))
#else
#error Native clock slice requires MSVC or the Clang x64 ABI test harness.
#endif
#define RTC_IMPL(name) sanc_host_##name
extern "C" {
#define SANC_RTC_EXPORT(symbol, entry) void sanc_guest_##entry(void);
#include "rtc_exports.inc"
#undef SANC_RTC_EXPORT
void sanc_guest_gettimeofday(void);
}
#if defined(_WIN32)
/* Precise UTC clock, independent of Winpthreads and the Windows tick period. */
static inline uint64_t sanc_clock_unix_us(void) {
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    uint64_t ticks=((uint64_t)now.dwHighDateTime<<32)|now.dwLowDateTime;
    return (ticks-UINT64_C(116444736000000000))/10;
}
#endif
#endif
