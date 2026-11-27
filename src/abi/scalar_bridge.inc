; SPDX-License-Identifier: GPL-2.0-only
SANC_SCALAR_BRIDGE MACRO guest_name, host_name, arg_count
    EXTERN host_name:PROC
    PUBLIC guest_name
    guest_name PROC FRAME
        sub rsp, 40
        .allocstack 40
        .endprolog
        IF arg_count GE 4
            mov r9, rcx
        ENDIF
        IF arg_count GE 3
            mov r8, rdx
        ENDIF
        IF arg_count GE 2
            mov rdx, rsi
        ENDIF
        IF arg_count GE 1
            mov rcx, rdi
        ENDIF
        call host_name
        add rsp, 40
        ret
    guest_name ENDP
ENDM
