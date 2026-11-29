; SPDX-License-Identifier: GPL-2.0-only
.code
include scalar_bridge.inc
EXTERN sanc_guest_call3:PROC
SANC_SCALAR_BRIDGE sanc_test_guest_seven, sanc_test_host_seven, 7
PUBLIC sanc_test_call3_preserved
sanc_test_call3_preserved PROC FRAME
    sub rsp, 216
    .allocstack 216
    mov [rsp+192], rdi
    .savereg rdi, 192
    mov [rsp+200], rsi
    .savereg rsi, 200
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
    mov rdi, 12345
    mov rsi, 67890
    pcmpeqd xmm6, xmm6
    pcmpeqd xmm7, xmm7
    pcmpeqd xmm8, xmm8
    pcmpeqd xmm9, xmm9
    pcmpeqd xmm10, xmm10
    pcmpeqd xmm11, xmm11
    pcmpeqd xmm12, xmm12
    pcmpeqd xmm13, xmm13
    pcmpeqd xmm14, xmm14
    pcmpeqd xmm15, xmm15
    lea rcx, test_guest3
    mov edx, 1
    mov r8d, 2
    mov r9d, 3
    call sanc_guest_call3
    cmp rax, 321
    jne check_failed
    cmp rdi, 12345
    jne check_failed
    cmp rsi, 67890
    jne check_failed
    pmovmskb eax, xmm6
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm7
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm8
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm9
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm10
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm11
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm12
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm13
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm14
    cmp eax, 0ffffh
    jne check_failed
    pmovmskb eax, xmm15
    cmp eax, 0ffffh
    jne check_failed
    mov eax, 1
    jmp check_done
check_failed:
    xor eax, eax
check_done:
    movaps xmm6, XMMWORD PTR [rsp+32]
    movaps xmm7, XMMWORD PTR [rsp+48]
    movaps xmm8, XMMWORD PTR [rsp+64]
    movaps xmm9, XMMWORD PTR [rsp+80]
    movaps xmm10, XMMWORD PTR [rsp+96]
    movaps xmm11, XMMWORD PTR [rsp+112]
    movaps xmm12, XMMWORD PTR [rsp+128]
    movaps xmm13, XMMWORD PTR [rsp+144]
    movaps xmm14, XMMWORD PTR [rsp+160]
    movaps xmm15, XMMWORD PTR [rsp+176]
    mov rdi, [rsp+192]
    mov rsi, [rsp+200]
    add rsp, 216
    ret
sanc_test_call3_preserved ENDP
test_guest3 PROC
    imul rax, rdx, 100
    imul rsi, rsi, 10
    add rax, rsi
    add rax, rdi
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
    ret
test_guest3 ENDP
; For the scalar guest entrypoints only: they preserve Win64 XMM nonvolatiles.
PUBLIC sanc_test_call7
sanc_test_call7 PROC FRAME
    sub rsp, 40
    .allocstack 40
    mov [rsp+16], rdi
    .savereg rdi, 16
    mov [rsp+24], rsi
    .savereg rsi, 24
    .endprolog
    mov rax, rcx
    mov rdi, [rdx]
    mov rsi, [rdx+8]
    mov rcx, [rdx+24]
    mov r8, [rdx+32]
    mov r9, [rdx+40]
    mov r10, [rdx+48]
    mov [rsp], r10
    mov rdx, [rdx+16]
    call rax
    mov rdi, [rsp+16]
    mov rsi, [rsp+24]
    add rsp, 40
    ret
sanc_test_call7 ENDP
PUBLIC sanc_test_isa_sse
sanc_test_isa_sse PROC
    sub rsp, 8
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    pcmpeqd xmm0, xmm0
    pcmpeqd xmm1, xmm1
    pcmpeqd xmm2, xmm2
    pcmpeqd xmm3, xmm3
    pcmpeqd xmm4, xmm4
    pcmpeqd xmm5, xmm5
    pcmpeqd xmm6, xmm6
    pcmpeqd xmm7, xmm7
    pcmpeqd xmm8, xmm8
    pcmpeqd xmm9, xmm9
    pcmpeqd xmm10, xmm10
    pcmpeqd xmm11, xmm11
    pcmpeqd xmm12, xmm12
    pcmpeqd xmm13, xmm13
    pcmpeqd xmm14, xmm14
    pcmpeqd xmm15, xmm15
    call rax
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm1
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm2
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm3
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm4
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm5
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm6
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm7
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm8
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm9
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm10
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm11
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm12
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm13
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm14
    cmp eax, 0ffffh
    jne vector_fail_0
    pmovmskb eax, xmm15
    cmp eax, 0ffffh
    jne vector_fail_0
    mov eax, 1
    jmp vector_done_0
vector_fail_0:
    xor eax, eax
vector_done_0:
    add rsp, 8
    ret
sanc_test_isa_sse ENDP
PUBLIC sanc_test_isa_avx
sanc_test_isa_avx PROC
    sub rsp, 8
    mov rax, rdi
    mov rdi, rsi
    mov rsi, rdx
    vxorps ymm0, ymm0, ymm0
    vcmpps ymm0, ymm0, ymm0, 0
    vxorps ymm1, ymm1, ymm1
    vcmpps ymm1, ymm1, ymm1, 0
    vxorps ymm2, ymm2, ymm2
    vcmpps ymm2, ymm2, ymm2, 0
    vxorps ymm3, ymm3, ymm3
    vcmpps ymm3, ymm3, ymm3, 0
    vxorps ymm4, ymm4, ymm4
    vcmpps ymm4, ymm4, ymm4, 0
    vxorps ymm5, ymm5, ymm5
    vcmpps ymm5, ymm5, ymm5, 0
    vxorps ymm6, ymm6, ymm6
    vcmpps ymm6, ymm6, ymm6, 0
    vxorps ymm7, ymm7, ymm7
    vcmpps ymm7, ymm7, ymm7, 0
    vxorps ymm8, ymm8, ymm8
    vcmpps ymm8, ymm8, ymm8, 0
    vxorps ymm9, ymm9, ymm9
    vcmpps ymm9, ymm9, ymm9, 0
    vxorps ymm10, ymm10, ymm10
    vcmpps ymm10, ymm10, ymm10, 0
    vxorps ymm11, ymm11, ymm11
    vcmpps ymm11, ymm11, ymm11, 0
    vxorps ymm12, ymm12, ymm12
    vcmpps ymm12, ymm12, ymm12, 0
    vxorps ymm13, ymm13, ymm13
    vcmpps ymm13, ymm13, ymm13, 0
    vxorps ymm14, ymm14, ymm14
    vcmpps ymm14, ymm14, ymm14, 0
    vxorps ymm15, ymm15, ymm15
    vcmpps ymm15, ymm15, ymm15, 0
    call rax
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm1
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm2
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm3
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm4
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm5
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm6
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm7
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm8
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm9
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm10
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm11
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm12
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm13
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm14
    cmp eax, 0ffffh
    jne vector_fail_1
    pmovmskb eax, xmm15
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm0, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm1, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm2, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm3, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm4, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm5, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm6, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm7, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm8, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm9, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm10, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm11, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm12, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm13, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm14, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    vextractf128 xmm0, ymm15, 1
    pmovmskb eax, xmm0
    cmp eax, 0ffffh
    jne vector_fail_1
    mov eax, 1
    jmp vector_done_1
vector_fail_1:
    xor eax, eax
vector_done_1:
    vzeroupper
    add rsp, 8
    ret
sanc_test_isa_avx ENDP
PUBLIC sanc_test_guest_trap
PUBLIC sanc_test_trap_return
sanc_test_guest_trap PROC
    sub rsp, 8
    call rdx
sanc_test_trap_return::
    add rsp, 8
    ret
sanc_test_guest_trap ENDP
END
