; SPDX-License-Identifier: GPL-2.0-only
.code
include scalar_bridge.inc
SANC_SCALAR_BRIDGE sanc_guest_loader_exit, sanc_host_loader_exit, 0
EXTERN sanc_host_loader_unresolved:PROC
PUBLIC sanc_guest_loader_unresolved
sanc_guest_loader_unresolved PROC FRAME
    sub rsp, 40
    .allocstack 40
    .endprolog
    mov ecx, edi
    mov rdx, rsi
    mov r8, [rsp+40] ; original guest return address, not the bridge's return
    call sanc_host_loader_unresolved
    int 3 ; host trap must not return
sanc_guest_loader_unresolved ENDP
END
