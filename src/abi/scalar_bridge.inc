; SPDX-License-Identifier: GPL-2.0-only
SANC_SCALAR_BRIDGE MACRO guest_name, host_name, arg_count
    IF arg_count GT 10
        .ERR <Scalar bridge supports at most ten integer or pointer arguments>
    ENDIF
    EXTERN host_name:PROC
    PUBLIC guest_name
    guest_name PROC FRAME
        IF arg_count GE 8
            sub rsp, 88
            .allocstack 88
        ELSEIF arg_count GE 5
            sub rsp, 56
            .allocstack 56
        ELSE
            sub rsp, 40
            .allocstack 40
        ENDIF
        .endprolog
        IF arg_count GE 10
            mov rax, QWORD PTR [rsp+120]
            mov QWORD PTR [rsp+72], rax
        ENDIF
        IF arg_count GE 9
            mov rax, QWORD PTR [rsp+112]
            mov QWORD PTR [rsp+64], rax
        ENDIF
        IF arg_count GE 8
            mov rax, QWORD PTR [rsp+104]
            mov QWORD PTR [rsp+56], rax
            mov rax, QWORD PTR [rsp+96]
            mov QWORD PTR [rsp+48], rax
        ELSEIF arg_count GE 7
            mov rax, QWORD PTR [rsp+64] ; seventh SysV argument above guest return address
            mov QWORD PTR [rsp+48], rax ; seventh Microsoft x64 argument
        ENDIF
        IF arg_count GE 6
            mov QWORD PTR [rsp+40], r9
        ENDIF
        IF arg_count GE 5
            mov QWORD PTR [rsp+32], r8
        ENDIF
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
        IF arg_count GE 8
            add rsp, 88
        ELSEIF arg_count GE 5
            add rsp, 56
        ELSE
            add rsp, 40
        ENDIF
        ret
    guest_name ENDP
ENDM
