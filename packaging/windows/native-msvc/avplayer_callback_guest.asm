; SPDX-License-Identifier: GPL-2.0-only
; Real System V fixtures. The C++ test must never call these with Win64 registers.
.code
PUBLIC av_callback_alloc
av_callback_alloc PROC
    mov [rdi], rsi
    mov [rdi+8], rdx
    mov rax, rdi
    ret
av_callback_alloc ENDP
PUBLIC av_callback_free
av_callback_free PROC
    mov [rdi], rsi
    ret
av_callback_free ENDP
PUBLIC av_callback_open
av_callback_open PROC
    mov [rdi], rsi
    mov eax, -9
    ret
av_callback_open ENDP
PUBLIC av_callback_close
av_callback_close PROC
    mov QWORD PTR [rdi], 1
    mov eax, -17
    ret
av_callback_close ENDP
PUBLIC av_callback_read
av_callback_read PROC
    mov [rdi], rsi
    mov [rdi+8], rdx
    mov [rdi+16], rcx
    mov BYTE PTR [rsi], 05ah
    pxor xmm6, xmm6
    pxor xmm15, xmm15
    mov eax, -7
    ret
av_callback_read ENDP
PUBLIC av_callback_size
av_callback_size PROC
    mov rax, 01234567887654321h
    ret
av_callback_size ENDP
PUBLIC av_callback_event
av_callback_event PROC
    mov [rdi], rsi
    mov [rdi+8], rdx
    mov [rdi+16], rcx
    ret
av_callback_event ENDP
END
