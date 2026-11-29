; SPDX-License-Identifier: GPL-2.0-only
; Called only by the ISA rewrite stubs (which save all GPRs and RFLAGS).
.code
EXTERN isa_emulate:PROC
PUBLIC sanc_isa_avx_enabled
sanc_isa_avx_enabled PROC FRAME
    push rbx
    .pushreg rbx
    .endprolog
    mov eax, 1
    cpuid
    and ecx, 18000000h
    xor eax, eax
    cmp ecx, 18000000h
    jne avx_done
    xor ecx, ecx
    xgetbv
    and eax, 6
    cmp eax, 6
    sete al
    movzx eax, al
avx_done:
    pop rbx
    ret
sanc_isa_avx_enabled ENDP
PUBLIC sanc_isa_guest_sse
sanc_isa_guest_sse PROC FRAME
    sub rsp, 552
    .allocstack 552
    .endprolog
    ; FXSAVE64 [rsp+32] (REX.W preserves full FIP/FDP).
    DB 048h,00Fh,0AEh,044h,024h,020h
    mov rcx, rdi
    mov rdx, rsi
    call isa_emulate
    ; FXRSTOR64 [rsp+32].
    DB 048h,00Fh,0AEh,04Ch,024h,020h
    add rsp, 552
    ret
sanc_isa_guest_sse ENDP
PUBLIC sanc_isa_guest_avx
sanc_isa_guest_avx PROC FRAME
    sub rsp, 1064
    .allocstack 1064
    .endprolog
    ; FXSAVE64 [rsp+32] (REX.W preserves full FIP/FDP).
    DB 048h,00Fh,0AEh,044h,024h,020h
    vmovdqu YMMWORD PTR [rsp+544], ymm0
    vmovdqu YMMWORD PTR [rsp+576], ymm1
    vmovdqu YMMWORD PTR [rsp+608], ymm2
    vmovdqu YMMWORD PTR [rsp+640], ymm3
    vmovdqu YMMWORD PTR [rsp+672], ymm4
    vmovdqu YMMWORD PTR [rsp+704], ymm5
    vmovdqu YMMWORD PTR [rsp+736], ymm6
    vmovdqu YMMWORD PTR [rsp+768], ymm7
    vmovdqu YMMWORD PTR [rsp+800], ymm8
    vmovdqu YMMWORD PTR [rsp+832], ymm9
    vmovdqu YMMWORD PTR [rsp+864], ymm10
    vmovdqu YMMWORD PTR [rsp+896], ymm11
    vmovdqu YMMWORD PTR [rsp+928], ymm12
    vmovdqu YMMWORD PTR [rsp+960], ymm13
    vmovdqu YMMWORD PTR [rsp+992], ymm14
    vmovdqu YMMWORD PTR [rsp+1024], ymm15
    vzeroupper
    mov rcx, rdi
    mov rdx, rsi
    call isa_emulate
    vmovdqu ymm0, YMMWORD PTR [rsp+544]
    vmovdqu ymm1, YMMWORD PTR [rsp+576]
    vmovdqu ymm2, YMMWORD PTR [rsp+608]
    vmovdqu ymm3, YMMWORD PTR [rsp+640]
    vmovdqu ymm4, YMMWORD PTR [rsp+672]
    vmovdqu ymm5, YMMWORD PTR [rsp+704]
    vmovdqu ymm6, YMMWORD PTR [rsp+736]
    vmovdqu ymm7, YMMWORD PTR [rsp+768]
    vmovdqu ymm8, YMMWORD PTR [rsp+800]
    vmovdqu ymm9, YMMWORD PTR [rsp+832]
    vmovdqu ymm10, YMMWORD PTR [rsp+864]
    vmovdqu ymm11, YMMWORD PTR [rsp+896]
    vmovdqu ymm12, YMMWORD PTR [rsp+928]
    vmovdqu ymm13, YMMWORD PTR [rsp+960]
    vmovdqu ymm14, YMMWORD PTR [rsp+992]
    vmovdqu ymm15, YMMWORD PTR [rsp+1024]
    ; FXRSTOR64 [rsp+32].
    DB 048h,00Fh,0AEh,04Ch,024h,020h
    add rsp, 1064
    ret
sanc_isa_guest_avx ENDP
END
