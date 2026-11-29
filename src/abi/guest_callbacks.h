// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANCTUARY_GUEST_CALLBACKS_H
#define SANCTUARY_GUEST_CALLBACKS_H
#include <stdint.h>
// Fixed signatures only. Unknown guest addresses must never be called as MSVC pointers.
#if defined(SANC_NATIVE_PRODUCTION)
#include "native_module.h"
#define SANC_CB_HOST SANC_MODULE_DEF
#elif defined(SANC_NATIVE_ABI_SLICE)
#if defined(_MSC_VER)
#define SANC_CB_HOST extern "C"
#elif defined(__clang__) && defined(__x86_64__)
#define SANC_CB_HOST extern "C" __attribute__((ms_abi))
#else
#error Unsupported native ABI compiler
#endif
#endif
#if defined(SANC_NATIVE_ABI_SLICE) || defined(SANC_NATIVE_PRODUCTION)
SANC_CB_HOST void sanc_call_guest_void0(uintptr_t address);
SANC_CB_HOST void sanc_call_guest_void1(uintptr_t address, void *argument);
#undef SANC_CB_HOST
#define SANC_CALL_PLAIN(callback) sanc_call_guest_void0((uintptr_t)(callback))
#define SANC_CALL_ARG(callback, argument) sanc_call_guest_void1((uintptr_t)(callback), (argument))
#else
// Preserve the compiler-generated SysV calls in the existing runtime.
#define SANC_CALL_PLAIN(callback) ((callback)())
#define SANC_CALL_ARG(callback, argument) ((callback)(argument))
#endif
#endif
