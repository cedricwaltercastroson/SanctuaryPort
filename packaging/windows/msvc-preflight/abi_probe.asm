; Independent MSVC/MASM experiment. Six uint64 arguments ONLY.
; No game code, no generic ABI dispatcher, no production runtime integration.
OPTION CASEMAP:NONE
EXTERN preflight_host:PROC
PUBLIC preflight_roundtrip
.code

; Microsoft x64 -> synthetic System V AMD64 guest.
; Preserve Windows nonvolatile registers which System V permits to be clobbered.
preflight_roundtrip PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 168
    .allocstack 168
    movaps xmmword ptr [rsp+0], xmm6
    .savexmm128 xmm6, 0
    movaps xmmword ptr [rsp+16], xmm7
    .savexmm128 xmm7, 16
    movaps xmmword ptr [rsp+32], xmm8
    .savexmm128 xmm8, 32
    movaps xmmword ptr [rsp+48], xmm9
    .savexmm128 xmm9, 48
    movaps xmmword ptr [rsp+64], xmm10
    .savexmm128 xmm10, 64
    movaps xmmword ptr [rsp+80], xmm11
    .savexmm128 xmm11, 80
    movaps xmmword ptr [rsp+96], xmm12
    .savexmm128 xmm12, 96
    movaps xmmword ptr [rsp+112], xmm13
    .savexmm128 xmm13, 112
    movaps xmmword ptr [rsp+128], xmm14
    .savexmm128 xmm14, 128
    movaps xmmword ptr [rsp+144], xmm15
    .savexmm128 xmm15, 144
    .endprolog
    mov rdi, rcx
    mov rsi, rdx
    mov rdx, r8
    mov rcx, r9
    mov r8, [rsp+224] ; original rsp + 40
    mov r9, [rsp+232] ; original rsp + 48
    call synthetic_guest
    movaps xmm6, xmmword ptr [rsp+0]
    movaps xmm7, xmmword ptr [rsp+16]
    movaps xmm8, xmmword ptr [rsp+32]
    movaps xmm9, xmmword ptr [rsp+48]
    movaps xmm10, xmmword ptr [rsp+64]
    movaps xmm11, xmmword ptr [rsp+80]
    movaps xmm12, xmmword ptr [rsp+96]
    movaps xmm13, xmmword ptr [rsp+112]
    movaps xmm14, xmmword ptr [rsp+128]
    movaps xmm15, xmmword ptr [rsp+144]
    add rsp, 168
    pop rsi
    pop rdi
    ret
preflight_roundtrip ENDP

; Synthetic guest independently checks the incoming System V register order.
synthetic_guest PROC FRAME
    sub rsp, 8
    .allocstack 8
    .endprolog
    cmp rdi, 11
    jne bad_args
    cmp rsi, 23
    jne bad_args
    cmp rdx, 37
    jne bad_args
    cmp rcx, 41
    jne bad_args
    cmp r8, 53
    jne bad_args
    cmp r9, 67
    jne bad_args
    call guest_to_host
    jmp guest_done
bad_args:
    xor eax, eax
guest_done:
    xor edi, edi
    xor esi, esi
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
    add rsp, 8
    ret
synthetic_guest ENDP

; System V -> Microsoft x64. Reserve shadow space and two stack arguments.
guest_to_host PROC FRAME
    sub rsp, 56
    .allocstack 56
    .endprolog
    mov [rsp+32], r8
    mov [rsp+40], r9
    mov r9, rcx
    mov r8, rdx
    mov rdx, rsi
    mov rcx, rdi
    call preflight_host
    add rsp, 56
    ret
guest_to_host ENDP
END
