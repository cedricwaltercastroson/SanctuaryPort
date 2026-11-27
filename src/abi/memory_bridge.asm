; SPDX-License-Identifier: GPL-2.0-only
; Fixed-signature scalar bridges. No floating-point, variadic or aggregate dispatch.
; SysV integer args: RDI, RSI, RDX, RCX. Windows: RCX, RDX, R8, R9.
; Each bridge reserves 32 bytes shadow space and aligns RSP before the call.
.code
SANC_SCALAR_BRIDGE MACRO guest_name, host_name, arg_count
    EXTERN host_name:PROC
    PUBLIC guest_name
    guest_name PROC FRAME
        sub rsp, 40
        .allocstack 40
        .endprolog
        IF arg_count GE 4
            mov r9, rcx
        ENDIF
        IF arg_count GE 3
            mov r8, rdx
        ENDIF
        IF arg_count GE 2
            mov rdx, rsi
        ENDIF
        IF arg_count GE 1
            mov rcx, rdi
        ENDIF
        call host_name
        add rsp, 40
        ret
    guest_name ENDP
ENDM

SANC_SCALAR_BRIDGE sanc_guest_memset, sanc_host_memset, 3
SANC_SCALAR_BRIDGE sanc_guest_memcpy, sanc_host_memcpy, 3
SANC_SCALAR_BRIDGE sanc_guest_memmove, sanc_host_memmove, 3
SANC_SCALAR_BRIDGE sanc_guest_memcmp, sanc_host_memcmp, 3
SANC_SCALAR_BRIDGE sanc_guest_strlen, sanc_host_strlen, 1
SANC_SCALAR_BRIDGE sanc_guest_procparam, sanc_host_procparam, 0
SANC_SCALAR_BRIDGE sanc_guest_set_heap_api, sanc_host_set_heap_api, 1
SANC_SCALAR_BRIDGE sanc_guest_init_env, sanc_host_init_env, 0
SANC_SCALAR_BRIDGE sanc_guest_tls_get_addr, sanc_host_tls_get_addr, 1
SANC_SCALAR_BRIDGE sanc_guest_guard_acquire, sanc_host_guard_acquire, 1
SANC_SCALAR_BRIDGE sanc_guest_guard_release, sanc_host_guard_release, 1
SANC_SCALAR_BRIDGE sanc_guest_guard_abort, sanc_host_guard_abort, 1

PUBLIC sanc_call_guest_void0
sanc_call_guest_void0 PROC FRAME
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
sanc_call_guest_void0 ENDP

PUBLIC sanc_call_guest_void1
sanc_call_guest_void1 PROC FRAME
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
sanc_call_guest_void1 ENDP

END
