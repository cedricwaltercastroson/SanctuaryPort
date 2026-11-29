; SPDX-License-Identifier: GPL-2.0-only
EXTERN sanc_thread_once_count:DWORD
.code
PUBLIC sanc_test_thread_once
sanc_test_thread_once PROC
    lock inc DWORD PTR [sanc_thread_once_count]
    ret
sanc_test_thread_once ENDP
PUBLIC sanc_test_thread_destructor
sanc_test_thread_destructor PROC
    lock inc DWORD PTR [rdi]
    ret
sanc_test_thread_destructor ENDP
PUBLIC sanc_test_thread_worker
sanc_test_thread_worker PROC
    push rbx
    mov rbx, rdi
    call QWORD PTR [rbx+0] ; self
    mov [rbx+80], rax
    call QWORD PTR [rbx+8] ; errno
    mov DWORD PTR [rax], 42
    mov [rbx+88], rax
    mov rdi, [rbx+40] ; once state
    mov rsi, [rbx+48] ; once function
    call QWORD PTR [rbx+16]
    test eax, eax
    jnz worker_error
    mov edi, DWORD PTR [rbx+56] ; key
    mov rsi, [rbx+64] ; key value/destructor counter
    call QWORD PTR [rbx+24]
    test eax, eax
    jnz worker_error
    mov ecx, DWORD PTR [rbx+72] ; TEB TLS slot displacement (0 on Linux)
    mov rax, QWORD PTR gs:[rcx]
    mov rax, QWORD PTR [rax-16]
    mov [rbx+96], rax
    cmp DWORD PTR [rbx+76], 0
    je worker_return
    mov rdi, rbx
    call QWORD PTR [rbx+32] ; exit, no return
worker_error:
    xor eax, eax
    pop rbx
    ret
worker_return:
    mov rax, rbx
    pop rbx
    ret
sanc_test_thread_worker ENDP
END
