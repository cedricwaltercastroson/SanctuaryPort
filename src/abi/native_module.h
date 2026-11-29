// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_MODULE_H
#define SANC_NATIVE_MODULE_H
#include <stdint.h>
#include <stddef.h>
#if defined(_MSC_VER) && !defined(__clang__)
#define SANC_MODULE_DEF
#elif defined(__clang__) && defined(__x86_64__)
#define SANC_MODULE_DEF __attribute__((ms_abi))
#else
#error This native module needs MSVC or the portable Clang ABI harness.
#endif
#endif
