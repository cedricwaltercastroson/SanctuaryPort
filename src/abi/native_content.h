// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_CONTENT_H
#define SANC_NATIVE_CONTENT_H
#include <stdint.h>
#include <stddef.h>
#if defined(_MSC_VER) && !defined(__clang__)
#define CONTENT_DEF
#elif defined(__clang__) && defined(__x86_64__)
#define CONTENT_DEF __attribute__((ms_abi))
#else
#error Native content requires MSVC or the portable Clang ABI test harness.
#endif
#define CONTENT_IMPL(name) sanc_host_##name
#define CONTENT_ENTRY(name) sanc_guest_##name
#ifdef __cplusplus
extern "C" {
#endif
#define SANC_CONTENT_EXPORT(nid, entry, arity) void sanc_guest_##entry(void);
#include "content_exports.inc"
#undef SANC_CONTENT_EXPORT
void runtime_content_configure(const uint32_t values[5]);
uintptr_t runtime_content_resolve(const char *name);
unsigned runtime_content_addons_ready(void);
void runtime_content_report(void);
#ifdef __cplusplus
}
#endif
#endif
