; SPDX-License-Identifier: GPL-2.0-only
.code
PUBLIC sanc_recovery_fault_read
sanc_recovery_fault_read PROC
    mov al, BYTE PTR [rcx]
    ret
sanc_recovery_fault_read ENDP

EXTERN sanctuary_longjmp:PROC
EXTERN sanc_recovery_invoke:PROC
; A deliberately clobbering callback: it never returns normally.
sanc_recovery_clobber PROC
    xor rbx, rbx
    xor rbp, rbp
    xor rdi, rdi
    xor rsi, rsi
    xor r12, r12
    xor r13, r13
    xor r14, r14
    xor r15, r15
    pxor xmm6, xmm6
    pxor xmm7, xmm7
    pxor xmm8, xmm8
    pxor xmm9, xmm9
    pxor xmm10, xmm10
    pxor xmm11, xmm11
    pxor xmm12, xmm12
    pxor xmm13, xmm13
    pxor xmm14, xmm14
    pxor xmm15, xmm15
    mov DWORD PTR [rsp+8], 03f80h
    ldmxcsr DWORD PTR [rsp+8]
    mov WORD PTR [rsp+12], 077fh
    fldcw WORD PTR [rsp+12]
    mov edx, 31
    jmp sanctuary_longjmp
sanc_recovery_clobber ENDP

PUBLIC sanc_recovery_registers
sanc_recovery_registers PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    sub rsp, 216
    .allocstack 216
    movaps XMMWORD PTR [rsp+32], xmm6
    .savexmm128 xmm6, 32
    movaps XMMWORD PTR [rsp+48], xmm7
    .savexmm128 xmm7, 48
    movaps XMMWORD PTR [rsp+64], xmm8
    .savexmm128 xmm8, 64
    movaps XMMWORD PTR [rsp+80], xmm9
    .savexmm128 xmm9, 80
    movaps XMMWORD PTR [rsp+96], xmm10
    .savexmm128 xmm10, 96
    movaps XMMWORD PTR [rsp+112], xmm11
    .savexmm128 xmm11, 112
    movaps XMMWORD PTR [rsp+128], xmm12
    .savexmm128 xmm12, 128
    movaps XMMWORD PTR [rsp+144], xmm13
    .savexmm128 xmm13, 144
    movaps XMMWORD PTR [rsp+160], xmm14
    .savexmm128 xmm14, 160
    movaps XMMWORD PTR [rsp+176], xmm15
    .savexmm128 xmm15, 176
    .endprolog
    stmxcsr DWORD PTR [rsp+192]
    fnstcw WORD PTR [rsp+196]
    mov DWORD PTR [rsp+200], 01f80h
    ldmxcsr DWORD PTR [rsp+200]
    mov WORD PTR [rsp+204], 037fh
    fldcw WORD PTR [rsp+204]
    mov rbx, 101
    mov rbp, 102
    mov rdi, 103
    mov rsi, 104
    mov r12, 105
    mov r13, 106
    mov r14, 107
    mov r15, 108
    pcmpeqd xmm6, xmm6
    psllq xmm6, 6
    pcmpeqd xmm7, xmm7
    psllq xmm7, 7
    pcmpeqd xmm8, xmm8
    psllq xmm8, 8
    pcmpeqd xmm9, xmm9
    psllq xmm9, 9
    pcmpeqd xmm10, xmm10
    psllq xmm10, 10
    pcmpeqd xmm11, xmm11
    psllq xmm11, 11
    pcmpeqd xmm12, xmm12
    psllq xmm12, 12
    pcmpeqd xmm13, xmm13
    psllq xmm13, 13
    pcmpeqd xmm14, xmm14
    psllq xmm14, 14
    pcmpeqd xmm15, xmm15
    psllq xmm15, 15
    lea rcx, sanc_recovery_clobber
    xor edx, edx
    call sanc_recovery_invoke
    cmp eax, 31
    jne recovery_registers_fail
    cmp rbx, 101
    jne recovery_registers_fail
    cmp rbp, 102
    jne recovery_registers_fail
    cmp rdi, 103
    jne recovery_registers_fail
    cmp rsi, 104
    jne recovery_registers_fail
    cmp r12, 105
    jne recovery_registers_fail
    cmp r13, 106
    jne recovery_registers_fail
    cmp r14, 107
    jne recovery_registers_fail
    cmp r15, 108
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 6
    pcmpeqb xmm1, xmm6
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 7
    pcmpeqb xmm1, xmm7
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 8
    pcmpeqb xmm1, xmm8
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 9
    pcmpeqb xmm1, xmm9
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 10
    pcmpeqb xmm1, xmm10
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 11
    pcmpeqb xmm1, xmm11
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 12
    pcmpeqb xmm1, xmm12
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 13
    pcmpeqb xmm1, xmm13
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 14
    pcmpeqb xmm1, xmm14
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    pcmpeqd xmm1, xmm1
    psllq xmm1, 15
    pcmpeqb xmm1, xmm15
    pmovmskb eax, xmm1
    cmp eax, 65535
    jne recovery_registers_fail
    stmxcsr DWORD PTR [rsp+200]
    cmp DWORD PTR [rsp+200], 01f80h
    jne recovery_registers_fail
    fnstcw WORD PTR [rsp+204]
    cmp WORD PTR [rsp+204], 037fh
    jne recovery_registers_fail
    xor eax, eax
    jmp recovery_registers_done
recovery_registers_fail:
    mov eax, 1
recovery_registers_done:
    ldmxcsr DWORD PTR [rsp+192]
    fldcw WORD PTR [rsp+196]
    movaps xmm15, XMMWORD PTR [rsp+176]
    movaps xmm14, XMMWORD PTR [rsp+160]
    movaps xmm13, XMMWORD PTR [rsp+144]
    movaps xmm12, XMMWORD PTR [rsp+128]
    movaps xmm11, XMMWORD PTR [rsp+112]
    movaps xmm10, XMMWORD PTR [rsp+96]
    movaps xmm9, XMMWORD PTR [rsp+80]
    movaps xmm8, XMMWORD PTR [rsp+64]
    movaps xmm7, XMMWORD PTR [rsp+48]
    movaps xmm6, XMMWORD PTR [rsp+32]
    add rsp, 216
    pop r15
    pop r14
    pop r13
    pop r12
    pop rsi
    pop rdi
    pop rbp
    pop rbx
    ret
sanc_recovery_registers ENDP
END
