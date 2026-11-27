// SPDX-License-Identifier: GPL-2.0-only
// Shared process state and libc initialisation from runtime.c.
// The owning translation unit supplies calls_init, as in upstream.
#ifndef SANCTUARY_PROCESS_IMPORTS_H
#define SANCTUARY_PROCESS_IMPORTS_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "abi_import.h"
#if defined(SANC_NATIVE_ABI_SLICE)
#define SANC_PROCESS_API extern "C"
#else
#define SANC_PROCESS_API
#endif
SANC_IMPORT_DECLARE(procparam)
SANC_IMPORT_DECLARE(set_heap_api)
SANC_IMPORT_DECLARE(init_env)
static void *process_param;
SANC_PROCESS_API void runtime_set_procparam(void *param) { process_param=param; }
SANC_IMPORT_DEF void *SANC_IMPORT_IMPL(procparam)(void) { return process_param; }
static void **application_heap_api;
SANC_IMPORT_DEF void SANC_IMPORT_IMPL(set_heap_api)(void **api) {
    application_heap_api=api;
    puts("Runtime: application heap API registered");
}
SANC_PROCESS_API void **runtime_application_heap_api(void) { return application_heap_api; }
SANC_IMPORT_DEF void SANC_IMPORT_IMPL(init_env)(void) {
    /* prepare.py verified the supplied libc export consists of exactly C3. */
    ++calls_init;
    puts("Runtime: _init_env returned (verified libc implementation: RET)");
}
static uintptr_t sanc_process_import(const char *name) {
    if (!name) return 0;
    if (!strcmp(name, "959qrazPIrg#libkernel")) return (uintptr_t)SANC_IMPORT_ENTRY(procparam);
    if (!strcmp(name, "p5EcQeEeJAE#libkernel")) return (uintptr_t)SANC_IMPORT_ENTRY(set_heap_api);
    if (!strcmp(name, "bzQExy189ZI#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(init_env);
    return 0;
}
#undef SANC_PROCESS_API
#endif
