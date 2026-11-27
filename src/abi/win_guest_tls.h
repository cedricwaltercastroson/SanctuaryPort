// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_WIN_GUEST_TLS_H
#define SANC_WIN_GUEST_TLS_H
#ifdef _WIN32
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
/* Claim before driver initialization, as in upstream. One low slot for the
 * process lifetime. Each host thread stores its own guest TCB in that slot. */
static INIT_ONCE sanc_guest_tls_once=INIT_ONCE_STATIC_INIT;
static DWORD sanc_guest_tls_slot=TLS_OUT_OF_INDEXES;
static BOOL CALLBACK sanc_guest_tls_init(PINIT_ONCE once, PVOID parameter, PVOID *context) {
    (void)once; (void)parameter; (void)context;
    sanc_guest_tls_slot=TlsAlloc();
    if (sanc_guest_tls_slot>=64) {
        fprintf(stderr,"STOP: no TEB TLS slot below 64 (got %lu)\n",sanc_guest_tls_slot);
        exit(21);
    }
    return TRUE;
}
static inline uint32_t sanc_guest_tcb_offset(void) {
    if (!InitOnceExecuteOnce(&sanc_guest_tls_once,sanc_guest_tls_init,NULL,NULL)) {
        fprintf(stderr,"STOP: guest TLS slot initialization failed (%lu)\n",GetLastError()); exit(21);
    }
    return 0x1480+8*(uint32_t)sanc_guest_tls_slot;
}
static inline void sanc_guest_tcb_set(void *base) {
    (void)sanc_guest_tcb_offset();
    if (!TlsSetValue(sanc_guest_tls_slot,base)) {
        fprintf(stderr,"STOP: TlsSetValue failed (%lu)\n",GetLastError()); exit(21);
    }
}
#endif
#endif
