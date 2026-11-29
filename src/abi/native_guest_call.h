// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_GUEST_CALL_H
#define SANC_NATIVE_GUEST_CALL_H
#include <stdint.h>
#include "native_module.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Microsoft x64 -> guest System V. Up to four integer/pointer arguments only.
 * Guest must obey its ABI and return normally; no C++/SEH unwind across guest frames. */
SANC_MODULE_DEF uint64_t sanc_guest_call3(uintptr_t entry, uint64_t a, uint64_t b, uint64_t c);
SANC_MODULE_DEF uint64_t sanc_guest_call4(uintptr_t entry, uint64_t a, uint64_t b, uint64_t c, uint64_t d);
void sanc_guest_loader_unresolved(void);
void sanc_guest_loader_exit(void);
void sanc_isa_guest_sse(void);
void sanc_isa_guest_avx(void);
SANC_MODULE_DEF int sanc_isa_avx_enabled(void);
#ifdef __cplusplus
}
#endif
#endif
