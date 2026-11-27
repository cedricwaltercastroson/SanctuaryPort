; Fixed-signature synthetic ABI fixtures. Not a production dispatcher.
OPTION CASEMAP:NONE
EXTERN extended_host_mixed:PROC
EXTERN extended_host_pair:PROC
EXTERN extended_host_varargs:PROC
EXTERN extended_host_raise:PROC
EXTERN extended_host_float:PROC
PUBLIC extended_mixed, extended_registers, extended_callback
PUBLIC extended_pair, extended_variadic, extended_bad_vararg_count, extended_unwind, extended_float
.code
extended_mixed PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 200
    .allocstack 200
    movaps xmmword ptr [rsp+32], xmm6
    .savexmm128 xmm6, 32
    movaps xmmword ptr [rsp+48], xmm7
    .savexmm128 xmm7, 48
    movaps xmmword ptr [rsp+64], xmm8
    .savexmm128 xmm8, 64
    movaps xmmword ptr [rsp+80], xmm9
    .savexmm128 xmm9, 80
    movaps xmmword ptr [rsp+96], xmm10
    .savexmm128 xmm10, 96
    movaps xmmword ptr [rsp+112], xmm11
    .savexmm128 xmm11, 112
    movaps xmmword ptr [rsp+128], xmm12
    .savexmm128 xmm12, 128
    movaps xmmword ptr [rsp+144], xmm13
    .savexmm128 xmm13, 144
    movaps xmmword ptr [rsp+160], xmm14
    .savexmm128 xmm14, 160
    movaps xmmword ptr [rsp+176], xmm15
    .savexmm128 xmm15, 176
    .endprolog
    mov rdi, rcx
    mov rsi, r8
    movapd xmm0, xmm1
    movapd xmm1, xmm3
    mov rdx, [rsp+256]
    mov rcx, [rsp+272]
    mov r8, [rsp+288]
    mov r9, [rsp+304]
    movsd xmm2, qword ptr [rsp+264]
    movsd xmm3, qword ptr [rsp+280]
    movsd xmm4, qword ptr [rsp+296]
    movsd xmm5, qword ptr [rsp+312]
    movsd xmm6, qword ptr [rsp+328]
    movsd xmm7, qword ptr [rsp+344]
    mov rax, [rsp+320]
    mov [rsp+0], rax
    mov rax, [rsp+336]
    mov [rsp+8], rax
    mov rax, [rsp+352]
    mov [rsp+16], rax
    mov rax, [rsp+360]
    mov [rsp+24], rax
    call mixed_guest
    movaps xmm6, xmmword ptr [rsp+32]
    movaps xmm7, xmmword ptr [rsp+48]
    movaps xmm8, xmmword ptr [rsp+64]
    movaps xmm9, xmmword ptr [rsp+80]
    movaps xmm10, xmmword ptr [rsp+96]
    movaps xmm11, xmmword ptr [rsp+112]
    movaps xmm12, xmmword ptr [rsp+128]
    movaps xmm13, xmmword ptr [rsp+144]
    movaps xmm14, xmmword ptr [rsp+160]
    movaps xmm15, xmmword ptr [rsp+176]
    add rsp, 200
    pop rsi
    pop rdi
    ret
extended_mixed ENDP

mixed_guest PROC
    mov rax, rsp
    and eax, 15
    cmp eax, 8
    jne mixed_bad
    cmp rdi, 11
    jne mixed_bad
    cmp rsi, 23
    jne mixed_bad
    cmp rdx, 37
    jne mixed_bad
    cmp rcx, 41
    jne mixed_bad
    cmp r8, 53
    jne mixed_bad
    cmp r9, 67
    jne mixed_bad
    movq rax, xmm0
    mov r10, 03FF4000000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm1
    mov r10, 0C004000000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm2
    mov r10, 0400E000000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm3
    mov r10, 04010800000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm4
    mov r10, 0C016000000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm5
    mov r10, 04019000000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm6
    mov r10, 0401F800000000000h
    cmp rax, r10
    jne mixed_bad
    movq rax, xmm7
    mov r10, 0C020800000000000h
    cmp rax, r10
    jne mixed_bad
    mov r10, 0000000000000004Fh
    cmp qword ptr [rsp+8], r10
    jne mixed_bad
    mov r10, 00000000000000061h
    cmp qword ptr [rsp+16], r10
    jne mixed_bad
    mov r10, 04023000000000000h
    cmp qword ptr [rsp+24], r10
    jne mixed_bad
    mov r10, 04024400000000000h
    cmp qword ptr [rsp+32], r10
    jne mixed_bad
    jmp mixed_to_host
mixed_bad:
    pxor xmm0, xmm0
    ret
mixed_guest ENDP

mixed_to_host PROC FRAME
    sub rsp, 152
    .allocstack 152
    .endprolog
    mov [rsp+32], rdx
    movsd qword ptr [rsp+40], xmm2
    mov [rsp+48], rcx
    movsd qword ptr [rsp+56], xmm3
    mov [rsp+64], r8
    movsd qword ptr [rsp+72], xmm4
    mov [rsp+80], r9
    movsd qword ptr [rsp+88], xmm5
    mov rax, [rsp+160]
    mov [rsp+96], rax
    movsd qword ptr [rsp+104], xmm6
    mov rax, [rsp+168]
    mov [rsp+112], rax
    movsd qword ptr [rsp+120], xmm7
    mov rax, [rsp+176]
    mov [rsp+128], rax
    mov rax, [rsp+184]
    mov [rsp+136], rax
    mov r8, rsi
    mov rcx, rdi
    movapd xmm3, xmm1
    movapd xmm1, xmm0
    call mixed_host_entry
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
    add rsp, 152
    ret
mixed_to_host ENDP

mixed_host_entry PROC
    mov rax, rsp
    and eax, 15
    cmp eax, 8
    jne mixed_host_bad
    mov qword ptr [rsp+8], 8
    mov qword ptr [rsp+16], 16
    mov qword ptr [rsp+24], 24
    mov qword ptr [rsp+32], 32
    jmp extended_host_mixed
mixed_host_bad:
    pxor xmm0, xmm0
    ret
mixed_host_entry ENDP

extended_registers PROC FRAME
    push rbx
    .pushreg rbx
    push rbp
    .pushreg rbp
    push r12
    .pushreg r12
    push r13
    .pushreg r13
    push r14
    .pushreg r14
    push r15
    .pushreg r15
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 312
    .allocstack 312
    movaps xmmword ptr [rsp+144], xmm6
    .savexmm128 xmm6, 144
    movaps xmmword ptr [rsp+160], xmm7
    .savexmm128 xmm7, 160
    movaps xmmword ptr [rsp+176], xmm8
    .savexmm128 xmm8, 176
    movaps xmmword ptr [rsp+192], xmm9
    .savexmm128 xmm9, 192
    movaps xmmword ptr [rsp+208], xmm10
    .savexmm128 xmm10, 208
    movaps xmmword ptr [rsp+224], xmm11
    .savexmm128 xmm11, 224
    movaps xmmword ptr [rsp+240], xmm12
    .savexmm128 xmm12, 240
    movaps xmmword ptr [rsp+256], xmm13
    .savexmm128 xmm13, 256
    movaps xmmword ptr [rsp+272], xmm14
    .savexmm128 xmm14, 272
    movaps xmmword ptr [rsp+288], xmm15
    .savexmm128 xmm15, 288
    .endprolog
    mov rax, 00000000000000025h
    mov [rsp+32], rax
    mov rax, 0400E000000000000h
    mov [rsp+40], rax
    mov rax, 00000000000000029h
    mov [rsp+48], rax
    mov rax, 04010800000000000h
    mov [rsp+56], rax
    mov rax, 00000000000000035h
    mov [rsp+64], rax
    mov rax, 0C016000000000000h
    mov [rsp+72], rax
    mov rax, 00000000000000043h
    mov [rsp+80], rax
    mov rax, 04019000000000000h
    mov [rsp+88], rax
    mov rax, 0000000000000004Fh
    mov [rsp+96], rax
    mov rax, 0401F800000000000h
    mov [rsp+104], rax
    mov rax, 00000000000000061h
    mov [rsp+112], rax
    mov rax, 0C020800000000000h
    mov [rsp+120], rax
    mov rax, 04023000000000000h
    mov [rsp+128], rax
    mov rax, 04024400000000000h
    mov [rsp+136], rax
    mov rbx, 00000001234567800h
    mov rbp, 00000001234567801h
    mov r12, 00000001234567802h
    mov r13, 00000001234567803h
    mov r14, 00000001234567804h
    mov r15, 00000001234567805h
    mov rdi, 00000001234567806h
    mov rsi, 00000001234567807h
    mov rax, 01122334455667706h
    movq xmm0, rax
    mov rax, 08877665544332206h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm6, xmm0
    mov rax, 01122334455667707h
    movq xmm0, rax
    mov rax, 08877665544332207h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm7, xmm0
    mov rax, 01122334455667708h
    movq xmm0, rax
    mov rax, 08877665544332208h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm8, xmm0
    mov rax, 01122334455667709h
    movq xmm0, rax
    mov rax, 08877665544332209h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm9, xmm0
    mov rax, 0112233445566770Ah
    movq xmm0, rax
    mov rax, 0887766554433220Ah
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm10, xmm0
    mov rax, 0112233445566770Bh
    movq xmm0, rax
    mov rax, 0887766554433220Bh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm11, xmm0
    mov rax, 0112233445566770Ch
    movq xmm0, rax
    mov rax, 0887766554433220Ch
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm12, xmm0
    mov rax, 0112233445566770Dh
    movq xmm0, rax
    mov rax, 0887766554433220Dh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm13, xmm0
    mov rax, 0112233445566770Eh
    movq xmm0, rax
    mov rax, 0887766554433220Eh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm14, xmm0
    mov rax, 0112233445566770Fh
    movq xmm0, rax
    mov rax, 0887766554433220Fh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    movdqa xmm15, xmm0
    mov rcx, 11
    mov r8, 23
    mov rax, 03FF4000000000000h
    movq xmm1, rax
    mov rax, 0C004000000000000h
    movq xmm3, rax
    call extended_mixed
    movq rax, xmm0
    mov r10, 0405EE80000000000h
    cmp rax, r10
    jne registers_bad
    mov rax, 00000001234567800h
    cmp rbx, rax
    jne registers_bad
    mov rax, 00000001234567801h
    cmp rbp, rax
    jne registers_bad
    mov rax, 00000001234567802h
    cmp r12, rax
    jne registers_bad
    mov rax, 00000001234567803h
    cmp r13, rax
    jne registers_bad
    mov rax, 00000001234567804h
    cmp r14, rax
    jne registers_bad
    mov rax, 00000001234567805h
    cmp r15, rax
    jne registers_bad
    mov rax, 00000001234567806h
    cmp rdi, rax
    jne registers_bad
    mov rax, 00000001234567807h
    cmp rsi, rax
    jne registers_bad
    mov rax, 01122334455667706h
    movq xmm0, rax
    mov rax, 08877665544332206h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm6
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 01122334455667707h
    movq xmm0, rax
    mov rax, 08877665544332207h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm7
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 01122334455667708h
    movq xmm0, rax
    mov rax, 08877665544332208h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm8
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 01122334455667709h
    movq xmm0, rax
    mov rax, 08877665544332209h
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm9
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Ah
    movq xmm0, rax
    mov rax, 0887766554433220Ah
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm10
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Bh
    movq xmm0, rax
    mov rax, 0887766554433220Bh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm11
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Ch
    movq xmm0, rax
    mov rax, 0887766554433220Ch
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm12
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Dh
    movq xmm0, rax
    mov rax, 0887766554433220Dh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm13
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Eh
    movq xmm0, rax
    mov rax, 0887766554433220Eh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm14
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov rax, 0112233445566770Fh
    movq xmm0, rax
    mov rax, 0887766554433220Fh
    movq xmm1, rax
    punpcklqdq xmm0, xmm1
    pcmpeqb xmm0, xmm15
    pmovmskb eax, xmm0
    cmp eax, 65535
    jne registers_bad
    mov eax, 1
    jmp registers_done
registers_bad:
    xor eax, eax
registers_done:
    movaps xmm6, xmmword ptr [rsp+144]
    movaps xmm7, xmmword ptr [rsp+160]
    movaps xmm8, xmmword ptr [rsp+176]
    movaps xmm9, xmmword ptr [rsp+192]
    movaps xmm10, xmmword ptr [rsp+208]
    movaps xmm11, xmmword ptr [rsp+224]
    movaps xmm12, xmmword ptr [rsp+240]
    movaps xmm13, xmmword ptr [rsp+256]
    movaps xmm14, xmmword ptr [rsp+272]
    movaps xmm15, xmmword ptr [rsp+288]
    add rsp, 312
    pop rsi
    pop rdi
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
extended_registers ENDP

extended_callback PROC FRAME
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
    mov rsi, r8
    movapd xmm0, xmm1
    call callback_guest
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
extended_callback ENDP

callback_guest PROC
    mov rax, rsp
    and eax, 15
    cmp eax, 8
    jne callback_bad
    cmp rdi, 101
    jne callback_bad
    cmp rsi, 303
    jne callback_bad
    movq rax, xmm0
    mov r10, 0C029800000000000h
    cmp rax, r10
    jne callback_bad
    mov rax, 0ABCDEF1234567890h
    ret
callback_bad:
    xor eax, eax
    ret
callback_guest ENDP

extended_pair PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 184
    .allocstack 184
    movaps xmmword ptr [rsp+16], xmm6
    .savexmm128 xmm6, 16
    movaps xmmword ptr [rsp+32], xmm7
    .savexmm128 xmm7, 32
    movaps xmmword ptr [rsp+48], xmm8
    .savexmm128 xmm8, 48
    movaps xmmword ptr [rsp+64], xmm9
    .savexmm128 xmm9, 64
    movaps xmmword ptr [rsp+80], xmm10
    .savexmm128 xmm10, 80
    movaps xmmword ptr [rsp+96], xmm11
    .savexmm128 xmm11, 96
    movaps xmmword ptr [rsp+112], xmm12
    .savexmm128 xmm12, 112
    movaps xmmword ptr [rsp+128], xmm13
    .savexmm128 xmm13, 128
    movaps xmmword ptr [rsp+144], xmm14
    .savexmm128 xmm14, 144
    movaps xmmword ptr [rsp+160], xmm15
    .savexmm128 xmm15, 160
    .endprolog
    mov [rsp], rcx
    mov rdi, [rdx]
    mov rsi, [rdx+8]
    mov rdx, r8
    call pair_to_host
    mov rcx, [rsp]
    mov [rcx], rax
    mov [rcx+8], rdx
    mov rax, rcx
    movaps xmm6, xmmword ptr [rsp+16]
    movaps xmm7, xmmword ptr [rsp+32]
    movaps xmm8, xmmword ptr [rsp+48]
    movaps xmm9, xmmword ptr [rsp+64]
    movaps xmm10, xmmword ptr [rsp+80]
    movaps xmm11, xmmword ptr [rsp+96]
    movaps xmm12, xmmword ptr [rsp+112]
    movaps xmm13, xmmword ptr [rsp+128]
    movaps xmm14, xmmword ptr [rsp+144]
    movaps xmm15, xmmword ptr [rsp+160]
    add rsp, 184
    pop rsi
    pop rdi
    ret
extended_pair ENDP

pair_to_host PROC FRAME
    sub rsp, 72
    .allocstack 72
    .endprolog
    mov [rsp+32], rdi
    mov [rsp+40], rsi
    mov r8, rdx
    lea rcx, [rsp+48]
    lea rdx, [rsp+32]
    call extended_host_pair
    mov rax, [rsp+48]
    mov rdx, [rsp+56]
    add rsp, 72
    ret
pair_to_host ENDP

extended_variadic PROC FRAME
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
    movq r10, xmm1
    cmp r10, rdx
    jne extended_variadic_bad
    movq r10, xmm3
    cmp r10, r9
    jne extended_variadic_bad
    mov rdi, rcx
    mov rsi, r8
    mov rdx, [rsp+224]
    movapd xmm0, xmm1
    movapd xmm1, xmm3
    movsd xmm2, qword ptr [rsp+232]
    mov eax, 3
    call variadic_to_host
    jmp extended_variadic_done
extended_variadic_bad:
    xor eax, eax
extended_variadic_done:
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
extended_variadic ENDP

extended_bad_vararg_count PROC FRAME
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
    movq r10, xmm1
    cmp r10, rdx
    jne extended_bad_vararg_count_bad
    movq r10, xmm3
    cmp r10, r9
    jne extended_bad_vararg_count_bad
    mov rdi, rcx
    mov rsi, r8
    mov rdx, [rsp+224]
    movapd xmm0, xmm1
    movapd xmm1, xmm3
    movsd xmm2, qword ptr [rsp+232]
    mov eax, 2
    call variadic_to_host
    jmp extended_bad_vararg_count_done
extended_bad_vararg_count_bad:
    xor eax, eax
extended_bad_vararg_count_done:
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
extended_bad_vararg_count ENDP

variadic_to_host PROC FRAME
    sub rsp, 56
    .allocstack 56
    .endprolog
    cmp al, 3
    jne variadic_bad
    mov [rsp+32], rdx
    movsd qword ptr [rsp+40], xmm2
    mov rcx, rdi
    mov r8, rsi
    movapd xmm3, xmm1
    movapd xmm1, xmm0
    movq rdx, xmm1
    movq r9, xmm3
    call extended_host_varargs
    jmp variadic_done
variadic_bad:
    xor eax, eax
variadic_done:
    add rsp, 56
    ret
variadic_to_host ENDP

extended_float PROC FRAME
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
    mov rdi, r8
    movaps xmm2, xmm3
    movss xmm3, dword ptr [rsp+224]
    call float_guest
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
extended_float ENDP

float_guest PROC
    mov rax, rsp
    and eax, 15
    cmp eax, 8
    jne float_bad
    cmp rdi, 99
    jne float_bad
    movd eax, xmm0
    cmp eax, 03FA00000h
    jne float_bad
    movd eax, xmm1
    cmp eax, 0C0200000h
    jne float_bad
    movd eax, xmm2
    cmp eax, 040700000h
    jne float_bad
    movd eax, xmm3
    cmp eax, 080000000h
    jne float_bad
    jmp float_to_host
float_bad:
    pxor xmm0, xmm0
    ret
float_guest ENDP

float_to_host PROC FRAME
    sub rsp, 40
    .allocstack 40
    .endprolog
    movss dword ptr [rsp+32], xmm3
    movaps xmm3, xmm2
    mov r8, rdi
    call extended_host_float
    add rsp, 40
    ret
float_to_host ENDP

extended_unwind PROC FRAME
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
    call unwind_guest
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
extended_unwind ENDP

unwind_guest PROC FRAME
    sub rsp, 40
    .allocstack 40
    .endprolog
    call extended_host_raise
    add rsp, 40
    ret
unwind_guest ENDP

END
