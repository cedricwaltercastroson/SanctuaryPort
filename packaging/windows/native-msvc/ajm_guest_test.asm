; SPDX-License-Identifier: GPL-2.0-only
; Host test adapter: invoke an actual guest AJM scalar import with ten arguments.
.code
PUBLIC sanc_test_guest_call10
sanc_test_guest_call10 PROC FRAME
    sub rsp, 56
    .allocstack 56
    mov [rsp+32], rdi
    .savereg rdi, 32
    mov [rsp+40], rsi
    .savereg rsi, 40
    .endprolog
    mov rax, rcx
    mov r10, rdx
    mov rdi, [r10]
    mov rsi, [r10+8]
    mov rdx, [r10+16]
    mov rcx, [r10+24]
    mov r8, [r10+32]
    mov r9, [r10+40]
    mov r11, [r10+48]
    mov [rsp], r11
    mov r11, [r10+56]
    mov [rsp+8], r11
    mov r11, [r10+64]
    mov [rsp+16], r11
    mov r11, [r10+72]
    mov [rsp+24], r11
    call rax
    mov rdi, [rsp+32]
    mov rsi, [rsp+40]
    add rsp, 56
    ret
sanc_test_guest_call10 ENDP
END
