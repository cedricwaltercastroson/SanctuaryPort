// SPDX-License-Identifier: GPL-2.0-only
// Preserve the guest 64-bit guard layout, independent of host C++ guard ABI.
#ifndef SANCTUARY_GUARD_IMPORTS_H
#define SANCTUARY_GUARD_IMPORTS_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "abi_import.h"
#if defined(SANC_NATIVE_PRODUCTION) && defined(_WIN32)
#include <windows.h>
static volatile LONG next_guard_owner=0;
static __declspec(thread) uint32_t guard_owner;
static uint64_t sanc_guard_load(uint64_t *p) { return (uint64_t)InterlockedCompareExchange64((volatile LONG64 *)p,0,0); }
static int sanc_guard_claim(uint64_t *p,uint64_t *expected,uint64_t value) {
    uint64_t old=(uint64_t)InterlockedCompareExchange64((volatile LONG64 *)p,(LONG64)value,(LONG64)*expected);
    if(old==*expected) return 1; *expected=old; return 0;
}
static void sanc_guard_publish(uint64_t *p) { InterlockedExchange64((volatile LONG64 *)p,1); }
static void sanc_guard_clear_owner(uint64_t *p) { InterlockedAnd64((volatile LONG64 *)p,(LONG64)UINT64_C(0xffffffff)); }
#define SANC_GUARD_NEXT() ((uint32_t)InterlockedIncrement(&next_guard_owner))
#define SANC_GUARD_COUNT(counter) InterlockedIncrement64((volatile LONG64 *)&(counter))
static void sanc_guard_yield(void) { if(!SwitchToThread()) Sleep(0); }
#elif defined(SANC_NATIVE_ABI_SLICE)
#include <atomic>
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <thread>
#endif
static std::atomic<uint32_t> next_guard_owner{1};
static thread_local uint32_t guard_owner;
static uint64_t sanc_guard_load(uint64_t *p) { return std::atomic_ref<uint64_t>(*p).load(std::memory_order_acquire); }
static int sanc_guard_claim(uint64_t *p, uint64_t *expected, uint64_t value) {
    return std::atomic_ref<uint64_t>(*p).compare_exchange_strong(*expected,value,std::memory_order_acq_rel,std::memory_order_acquire);
}
static void sanc_guard_publish(uint64_t *p) { std::atomic_ref<uint64_t>(*p).store(1,std::memory_order_release); }
static void sanc_guard_clear_owner(uint64_t *p) { std::atomic_ref<uint64_t>(*p).fetch_and(UINT64_C(0xffffffff),std::memory_order_release); }
#define SANC_GUARD_NEXT() next_guard_owner.fetch_add(1)
#define SANC_GUARD_COUNT(counter) (counter).fetch_add(1)
static void sanc_guard_yield(void) {
#if defined(_WIN32)
    if (!SwitchToThread()) Sleep(0);
#else
    std::this_thread::yield();
#endif
}
#else
#include <stdatomic.h>
#include <sched.h>
static _Atomic uint32_t next_guard_owner=1;
static _Thread_local uint32_t guard_owner;
static uint64_t sanc_guard_load(uint64_t *p) { return atomic_load_explicit((_Atomic uint64_t *)p,memory_order_acquire); }
static int sanc_guard_claim(uint64_t *p, uint64_t *expected, uint64_t value) {
    return atomic_compare_exchange_strong_explicit((_Atomic uint64_t *)p,expected,value,memory_order_acq_rel,memory_order_acquire);
}
static void sanc_guard_publish(uint64_t *p) { atomic_store_explicit((_Atomic uint64_t *)p,1,memory_order_release); }
static void sanc_guard_clear_owner(uint64_t *p) { atomic_fetch_and_explicit((_Atomic uint64_t *)p,UINT64_C(0xffffffff),memory_order_release); }
#define SANC_GUARD_NEXT() atomic_fetch_add(&next_guard_owner,1)
#define SANC_GUARD_COUNT(counter) atomic_fetch_add(&(counter),1)
static void sanc_guard_yield(void) { sched_yield(); }
#endif
SANC_IMPORT_DECLARE(guard_acquire)
SANC_IMPORT_DECLARE(guard_release)
SANC_IMPORT_DECLARE(guard_abort)
// Counters are owned by the including runtime translation unit.
SANC_IMPORT_DEF int SANC_IMPORT_IMPL(guard_acquire)(uint64_t *guard) {
    if (!guard_owner) guard_owner=SANC_GUARD_NEXT();
    if (!guard_owner) { fputs("STOP: static guard owner exhausted\n",stderr); exit(21); }
    for (;;) {
        uint64_t expected=0;
        if (sanc_guard_load(guard)&1) return 0;
        if (sanc_guard_claim(guard,&expected,(uint64_t)guard_owner<<32)) break;
        if (expected&1) return 0;
        if ((uint32_t)(expected>>32)==guard_owner) {
            fputs("STOP: recursive/concurrent static initialization is not supported yet\n",stderr); exit(21);
        }
        sanc_guard_yield();
    }
    SANC_GUARD_COUNT(guards_acquired);
    return 1;
}
SANC_IMPORT_DEF void SANC_IMPORT_IMPL(guard_release)(uint64_t *guard) {
    sanc_guard_publish(guard);
    SANC_GUARD_COUNT(guards_released);
}
SANC_IMPORT_DEF void SANC_IMPORT_IMPL(guard_abort)(uint64_t *guard) { sanc_guard_clear_owner(guard); }
static uintptr_t sanc_guard_import(const char *name) {
    if (!name) return 0;
    if (!strcmp(name,"3GPpjQdAMTw#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(guard_acquire);
    if (!strcmp(name,"9rAeANT2tyE#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(guard_release);
    if (!strcmp(name,"2emaaluWzUw#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(guard_abort);
    return 0;
}
#undef SANC_GUARD_NEXT
#undef SANC_GUARD_COUNT
#endif
