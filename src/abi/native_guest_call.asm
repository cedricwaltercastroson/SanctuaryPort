; SPDX-License-Identifier: GPL-2.0-only
.code
PUBLIC sanc_guest_call3
sanc_guest_call3 PROC FRAME
    sub rsp, 184
    .allocstack 184
    mov [rsp+160], rdi
    .savereg rdi, 160
    mov [rsp+168], rsi
    .savereg rsi, 168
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
    mov rax, rcx
    mov rdi, rdx
    mov rsi, r8
    mov rdx, r9
    call rax
    movaps xmm6, XMMWORD PTR [rsp+0]
    movaps xmm7, XMMWORD PTR [rsp+16]
    movaps xmm8, XMMWORD PTR [rsp+32]
    movaps xmm9, XMMWORD PTR [rsp+48]
    movaps xmm10, XMMWORD PTR [rsp+64]
    movaps xmm11, XMMWORD PTR [rsp+80]
    movaps xmm12, XMMWORD PTR [rsp+96]
    movaps xmm13, XMMWORD PTR [rsp+112]
    movaps xmm14, XMMWORD PTR [rsp+128]
    movaps xmm15, XMMWORD PTR [rsp+144]
    mov rdi, [rsp+160]
    mov rsi, [rsp+168]
    add rsp, 184
    ret
sanc_guest_call3 ENDP
PUBLIC sanc_guest_call4
sanc_guest_call4 PROC FRAME
    sub rsp, 184
    .allocstack 184
    mov [rsp+160], rdi
    .savereg rdi, 160
    mov [rsp+168], rsi
    .savereg rsi, 168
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
    mov rax, rcx
    mov rdi, rdx
    mov rsi, r8
    mov rdx, r9
    mov rcx, [rsp+224] ; fifth Microsoft argument (entry + four guest words)
    call rax
    movaps xmm6, XMMWORD PTR [rsp+0]
    movaps xmm7, XMMWORD PTR [rsp+16]
    movaps xmm8, XMMWORD PTR [rsp+32]
    movaps xmm9, XMMWORD PTR [rsp+48]
    movaps xmm10, XMMWORD PTR [rsp+64]
    movaps xmm11, XMMWORD PTR [rsp+80]
    movaps xmm12, XMMWORD PTR [rsp+96]
    movaps xmm13, XMMWORD PTR [rsp+112]
    movaps xmm14, XMMWORD PTR [rsp+128]
    movaps xmm15, XMMWORD PTR [rsp+144]
    mov rdi, [rsp+160]
    mov rsi, [rsp+168]
    add rsp, 184
    ret
sanc_guest_call4 ENDP
END
