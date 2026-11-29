// SPDX-License-Identifier: GPL-2.0-only
// Shared fixed-signature import declarations. Native entrypoints are address-only.
#ifndef SANCTUARY_ABI_IMPORT_H
#define SANCTUARY_ABI_IMPORT_H
#if defined(SANC_NATIVE_PRODUCTION)
#include "native_module.h"
#define SANC_IMPORT_DEF SANC_MODULE_DEF
#define SANC_IMPORT_IMPL(name) sanc_host_##name
#define SANC_IMPORT_ENTRY(name) sanc_guest_##name
#define SANC_IMPORT_DECLARE(name) void sanc_guest_##name(void);
#elif defined(SANC_NATIVE_ABI_SLICE)
#if defined(_MSC_VER)
#define SANC_IMPORT_DEF extern "C"
#elif defined(__clang__) && defined(__x86_64__)
#define SANC_IMPORT_DEF extern "C" __attribute__((ms_abi))
#else
#error Unsupported native ABI compiler
#endif
#define SANC_IMPORT_IMPL(name) sanc_host_##name
#define SANC_IMPORT_ENTRY(name) sanc_guest_##name
#define SANC_IMPORT_DECLARE(name) extern "C" void sanc_guest_##name(void);
#else
#ifndef ABI
#error Include runtime.h first for the upstream ABI.
#endif
#define SANC_IMPORT_DEF static ABI
#define SANC_IMPORT_IMPL(name) guest_##name
#define SANC_IMPORT_ENTRY(name) guest_##name
#define SANC_IMPORT_DECLARE(name)
#endif
#endif
