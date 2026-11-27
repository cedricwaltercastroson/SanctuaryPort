// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_WIN_RECOVERY_H
#define SANC_WIN_RECOVERY_H
#ifdef _WIN32
#include <windows.h>
#include <stdint.h>
/* Only call after the caller has identified a recoverable access violation.
 * The assembly restore never returns to the synthetic stack frame. */
static inline void sanc_redirect_recovery(CONTEXT *context, const void *buffer, uintptr_t entry) {
    context->Rsp=((context->Rsp-128)&~(DWORD64)15)-40;
    context->Rcx=(DWORD64)(uintptr_t)buffer;
    context->Rdx=1;
    context->Rip=(DWORD64)entry;
}
#endif
#endif
