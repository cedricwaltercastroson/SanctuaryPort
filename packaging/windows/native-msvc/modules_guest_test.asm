; SPDX-License-Identifier: GPL-2.0-only
.code
PUBLIC sanc_test_call_guest6
sanc_test_call_guest6 PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 168
    .allocstack 168
    movaps XMMWORD PTR [rsp+0], xmm6
    .savexmm128 xmm6, 0
    movaps XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    movaps XMMWORD PTR [rsp+32], xmm8
    .savexmm128 xmm8, 32
    movaps XMMWORD PTR [rsp+48], xmm9
    .savexmm128 xmm9, 48
    movaps XMMWORD PTR [rsp+64], xmm10
    .savexmm128 xmm10, 64
    movaps XMMWORD PTR [rsp+80], xmm11
    .savexmm128 xmm11, 80
    movaps XMMWORD PTR [rsp+96], xmm12
    .savexmm128 xmm12, 96
    movaps XMMWORD PTR [rsp+112], xmm13
    .savexmm128 xmm13, 112
    movaps XMMWORD PTR [rsp+128], xmm14
    .savexmm128 xmm14, 128
    movaps XMMWORD PTR [rsp+144], xmm15
    .savexmm128 xmm15, 144
    .endprolog
    mov r11, rcx
    mov rdi, rdx
    mov rsi, r8
    mov rdx, r9
    mov rcx, QWORD PTR [rsp+224]
    mov r8, QWORD PTR [rsp+232]
    mov r9, QWORD PTR [rsp+240]
    call r11
    movaps xmm15, XMMWORD PTR [rsp+144]
    movaps xmm14, XMMWORD PTR [rsp+128]
    movaps xmm13, XMMWORD PTR [rsp+112]
    movaps xmm12, XMMWORD PTR [rsp+96]
    movaps xmm11, XMMWORD PTR [rsp+80]
    movaps xmm10, XMMWORD PTR [rsp+64]
    movaps xmm9, XMMWORD PTR [rsp+48]
    movaps xmm8, XMMWORD PTR [rsp+32]
    movaps xmm7, XMMWORD PTR [rsp+16]
    movaps xmm6, XMMWORD PTR [rsp+0]
    add rsp, 168
    pop rsi
    pop rdi
    ret
sanc_test_call_guest6 ENDP

PUBLIC sanc_test_call_guest_real
sanc_test_call_guest_real PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 168
    .allocstack 168
    movaps XMMWORD PTR [rsp+0], xmm6
    .savexmm128 xmm6, 0
    movaps XMMWORD PTR [rsp+16], xmm7
    .savexmm128 xmm7, 16
    movaps XMMWORD PTR [rsp+32], xmm8
    .savexmm128 xmm8, 32
    movaps XMMWORD PTR [rsp+48], xmm9
    .savexmm128 xmm9, 48
    movaps XMMWORD PTR [rsp+64], xmm10
    .savexmm128 xmm10, 64
    movaps XMMWORD PTR [rsp+80], xmm11
    .savexmm128 xmm11, 80
    movaps XMMWORD PTR [rsp+96], xmm12
    .savexmm128 xmm12, 96
    movaps XMMWORD PTR [rsp+112], xmm13
    .savexmm128 xmm13, 112
    movaps XMMWORD PTR [rsp+128], xmm14
    .savexmm128 xmm14, 128
    movaps XMMWORD PTR [rsp+144], xmm15
    .savexmm128 xmm15, 144
    .endprolog
    mov r11, rcx
    mov rdi, rdx
    movaps xmm0, xmm2
    call r11
    movaps xmm15, XMMWORD PTR [rsp+144]
    movaps xmm14, XMMWORD PTR [rsp+128]
    movaps xmm13, XMMWORD PTR [rsp+112]
    movaps xmm12, XMMWORD PTR [rsp+96]
    movaps xmm11, XMMWORD PTR [rsp+80]
    movaps xmm10, XMMWORD PTR [rsp+64]
    movaps xmm9, XMMWORD PTR [rsp+48]
    movaps xmm8, XMMWORD PTR [rsp+32]
    movaps xmm7, XMMWORD PTR [rsp+16]
    movaps xmm6, XMMWORD PTR [rsp+0]
    add rsp, 168
    pop rsi
    pop rdi
    ret
sanc_test_call_guest_real ENDP

END
