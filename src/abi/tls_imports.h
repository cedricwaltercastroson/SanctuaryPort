// SPDX-License-Identifier: GPL-2.0-only
// Dynamic linked-module TLS. Module 1 and guest FS base belong to the loader.
#ifndef SANCTUARY_TLS_IMPORTS_H
#define SANCTUARY_TLS_IMPORTS_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "abi_import.h"
#if defined(SANC_NATIVE_PRODUCTION) && defined(_MSC_VER)
#define SANC_TLS_LOCAL __declspec(thread)
#define SANC_TLS_API
#elif defined(SANC_NATIVE_ABI_SLICE)
#define SANC_TLS_LOCAL thread_local
#define SANC_TLS_API extern "C"
#else
#define SANC_TLS_LOCAL _Thread_local
#define SANC_TLS_API
#endif
#define TLS_MODULES 8
static struct { const void *data; uint64_t filesz, memsz; } tls_modules[TLS_MODULES];
static SANC_TLS_LOCAL unsigned char *tls_blocks[TLS_MODULES];
SANC_IMPORT_DECLARE(tls_get_addr)
// Registration remains a loader-startup operation, before guest threads run.
SANC_TLS_API void runtime_set_module_tls(uint64_t module, const void *data, uint64_t filesz, uint64_t memsz) {
    if (module<2 || module>=TLS_MODULES) { fputs("STOP: unsupported TLS module id\n",stderr); exit(21); }
    if (filesz>memsz || memsz>SIZE_MAX) { fputs("STOP: invalid TLS module size\n",stderr); exit(21); }
    tls_modules[module].data=data; tls_modules[module].filesz=filesz; tls_modules[module].memsz=memsz;
}
SANC_TLS_API void runtime_set_libc_tls(const void *data, uint64_t filesz, uint64_t memsz) { runtime_set_module_tls(2,data,filesz,memsz); }
SANC_IMPORT_DEF void *SANC_IMPORT_IMPL(tls_get_addr)(const uint64_t *index) {
    if (!index || index[0]<2 || index[0]>=TLS_MODULES || !tls_modules[index[0]].data || index[1]>=tls_modules[index[0]].memsz) {
        fputs("STOP: unsupported TLS module/offset\n",stderr); exit(21);
    }
    unsigned char **block=&tls_blocks[index[0]];
    if (!*block) {
        *block=(unsigned char *)calloc(1,(size_t)tls_modules[index[0]].memsz);
        if (!*block) { fputs("Cannot allocate module TLS\n",stderr); exit(1); }
        memcpy(*block,tls_modules[index[0]].data,(size_t)tls_modules[index[0]].filesz);
    }
    // Retain upstream allocation lifetime; do not reclaim guest TLS on thread exit yet.
    return *block+index[1];
}
static uintptr_t sanc_tls_import(const char *name) {
    return name && !strcmp(name,"vNe1w4diLCs#libkernel") ? (uintptr_t)SANC_IMPORT_ENTRY(tls_get_addr) : 0;
}
#undef SANC_TLS_LOCAL
#undef SANC_TLS_API
#endif
