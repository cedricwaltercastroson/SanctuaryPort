; SPDX-License-Identifier: GPL-2.0-only
.code
; Guest thunk: (entry, array of 5 scalar arguments), called by sanc_guest_call3.
PUBLIC sanc_test_remaining_call5
sanc_test_remaining_call5 PROC
    mov rax,rdi
    mov r10,rsi
    mov rdi,QWORD PTR [r10]
    mov rsi,QWORD PTR [r10+8]
    mov rdx,QWORD PTR [r10+16]
    mov rcx,QWORD PTR [r10+24]
    mov r8,QWORD PTR [r10+32]
    sub rsp,8
    call rax
    add rsp,8
    ret
sanc_test_remaining_call5 ENDP
END
