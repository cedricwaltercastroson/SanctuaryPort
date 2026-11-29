; SPDX-License-Identifier: GPL-2.0-only
.code
PUBLIC sanc_test_core_destructor
sanc_test_core_destructor PROC
    inc DWORD PTR [rdi]
    ret
sanc_test_core_destructor ENDP
END
