; SPDX-License-Identifier: GPL-2.0-only
; Native MSVC alternative to the recovery assembly in compat_win.c.
; Same 256-byte buffer layout. Only assembly may call sanctuary_setjmp in an
; MSVC build: the compiler cannot express custom returns-twice semantics.
.code
PUBLIC sanctuary_setjmp
sanctuary_setjmp PROC
    mov [rcx+0], rbx
    mov [rcx+8], rbp
    mov [rcx+16], rdi
    mov [rcx+24], rsi
    mov [rcx+32], r12
    mov [rcx+40], r13
    mov [rcx+48], r14
    mov [rcx+56], r15
    lea rdx, [rsp+8]
    mov [rcx+64], rdx
    mov rdx, [rsp]
    mov [rcx+72], rdx
    movups XMMWORD PTR [rcx+80], xmm6
    movups XMMWORD PTR [rcx+96], xmm7
    movups XMMWORD PTR [rcx+112], xmm8
    movups XMMWORD PTR [rcx+128], xmm9
    movups XMMWORD PTR [rcx+144], xmm10
    movups XMMWORD PTR [rcx+160], xmm11
    movups XMMWORD PTR [rcx+176], xmm12
    movups XMMWORD PTR [rcx+192], xmm13
    movups XMMWORD PTR [rcx+208], xmm14
    movups XMMWORD PTR [rcx+224], xmm15
    stmxcsr DWORD PTR [rcx+240]
    fnstcw WORD PTR [rcx+244]
    xor eax, eax
    ret
sanctuary_setjmp ENDP
PUBLIC sanctuary_longjmp
sanctuary_longjmp PROC
    mov eax, edx
    test eax, eax
    jnz recovery_value
    mov eax, 1
recovery_value:
    mov rbx, [rcx+0]
    mov rbp, [rcx+8]
    mov rdi, [rcx+16]
    mov rsi, [rcx+24]
    mov r12, [rcx+32]
    mov r13, [rcx+40]
    mov r14, [rcx+48]
    mov r15, [rcx+56]
    movups xmm6, XMMWORD PTR [rcx+80]
    movups xmm7, XMMWORD PTR [rcx+96]
    movups xmm8, XMMWORD PTR [rcx+112]
    movups xmm9, XMMWORD PTR [rcx+128]
    movups xmm10, XMMWORD PTR [rcx+144]
    movups xmm11, XMMWORD PTR [rcx+160]
    movups xmm12, XMMWORD PTR [rcx+176]
    movups xmm13, XMMWORD PTR [rcx+192]
    movups xmm14, XMMWORD PTR [rcx+208]
    movups xmm15, XMMWORD PTR [rcx+224]
    ldmxcsr DWORD PTR [rcx+240]
    fldcw WORD PTR [rcx+244]
    mov rsp, [rcx+64]
    jmp QWORD PTR [rcx+72]
sanctuary_longjmp ENDP

; int sanc_recovery_invoke(callback, argument)
; Callback is a Microsoft x64 function accepting (buffer, argument).
; Returns 0 on normal completion, or the nonzero restored jump value.
; Do not use with C++ destructors, locks, or other resources requiring unwinding.
PUBLIC sanc_recovery_invoke
sanc_recovery_invoke PROC FRAME
    sub rsp, 312
    .allocstack 312
    .endprolog
    mov [rsp+288], rcx
    mov [rsp+296], rdx
    lea rcx, [rsp+32]
    call sanctuary_setjmp
    test eax, eax
    jnz recovery_done
    lea rcx, [rsp+32]
    mov rdx, [rsp+296]
    call QWORD PTR [rsp+288]
    xor eax, eax
recovery_done:
    add rsp, 312
    ret
sanc_recovery_invoke ENDP
END
