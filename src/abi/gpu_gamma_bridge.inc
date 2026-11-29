; SPDX-License-Identifier: GPL-2.0-only
; (pointer, float) SysV uses RDI/XMM0, Win64 uses RCX/XMM1.
SANC_GPU_GAMMA_BRIDGE MACRO guest_name, host_name
    EXTERN host_name:PROC
    PUBLIC guest_name
    guest_name PROC FRAME
        sub rsp, 40
        .allocstack 40
        .endprolog
        mov rcx, rdi
        movaps xmm1, xmm0
        call host_name
        add rsp, 40
        ret
    guest_name ENDP
ENDM
