; SPDX-License-Identifier: GPL-2.0-only
include scalar_bridge.inc
include gpu_gamma_bridge.inc
.code
SANC_SCALAR_BRIDGE sanc_gpu_guest_test_zero, sanc_gpu_host_test_zero, 0
SANC_SCALAR_BRIDGE sanc_gpu_guest_test_narrow, sanc_gpu_host_test_narrow, 2
SANC_SCALAR_BRIDGE sanc_gpu_guest_test_wide, sanc_gpu_host_test_wide, 10
SANC_SCALAR_BRIDGE sanc_gpu_guest_test_pointer, sanc_gpu_host_test_pointer, 1
SANC_GPU_GAMMA_BRIDGE sanc_gpu_guest_test_gamma, sanc_gpu_host_test_gamma
PUBLIC sanc_gpu_test_calls
sanc_gpu_test_calls PROC FRAME
    push rdi
    .pushreg rdi
    push rsi
    .pushreg rsi
    sub rsp, 56
    .allocstack 56
    .endprolog
    call sanc_gpu_guest_test_zero
    mov rdx, 0123456789abcdef0h
    cmp rax, rdx
    jne bad
    mov rdi, 0deadbeeffffffff9h
    mov rsi, 0deadbeef00000001h
    call sanc_gpu_guest_test_narrow
    cmp eax, -7
    jne bad
    mov rdi, 0deadbeeffffffff9h
    mov rsi, 0deadbeef00000000h
    call sanc_gpu_guest_test_narrow
    test eax, eax
    jne bad
    mov rdi, 1
    mov rsi, 2
    mov rdx, 3
    mov rcx, 4
    mov r8, 5
    mov r9, 6
    mov QWORD PTR [rsp], 7
    mov QWORD PTR [rsp+8], 8
    mov QWORD PTR [rsp+16], 9
    mov QWORD PTR [rsp+24], 10
    call sanc_gpu_guest_test_wide
    cmp rax, 385
    jne bad
    lea rdi, [rsp+40]
    call sanc_gpu_guest_test_pointer
    lea rdx, [rsp+40]
    cmp rax, rdx
    jne bad
    lea rdi, [rsp+40]
    mov eax, 03fc00000h
    movd xmm0, eax
    call sanc_gpu_guest_test_gamma
    cmp eax, -7
    jne bad
    cmp DWORD PTR [rsp+40], 150
    jne bad
    xor eax, eax
    jmp done
bad:
    mov eax, 1
done:
    add rsp, 56
    pop rsi
    pop rdi
    ret
sanc_gpu_test_calls ENDP
PUBLIC sanc_gpu_test_walker
sanc_gpu_test_walker PROC
    mov eax, DWORD PTR [rdi+4]
    mov DWORD PTR [rsi], eax
    mov eax, DWORD PTR [rdi]
    mov DWORD PTR [rsi+4], eax
    ret
sanc_gpu_test_walker ENDP
END
