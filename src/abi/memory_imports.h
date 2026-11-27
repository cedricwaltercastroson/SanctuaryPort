// SPDX-License-Identifier: GPL-2.0-only
// Shared implementation of the five libc memory imports from runtime.c.
// Include once in the owning translation unit; count operations at the original site.
#ifndef SANCTUARY_MEMORY_IMPORTS_H
#define SANCTUARY_MEMORY_IMPORTS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#if !defined(SANC_MEMORY_COUNT)
#error Define SANC_MEMORY_COUNT() before including this file.
#endif
#include "abi_import.h"
SANC_IMPORT_DECLARE(memset)
SANC_IMPORT_DECLARE(memcpy)
SANC_IMPORT_DECLARE(memmove)
SANC_IMPORT_DECLARE(memcmp)
SANC_IMPORT_DECLARE(strlen)
SANC_IMPORT_DEF void *SANC_IMPORT_IMPL(memset)(void *dst, int value, size_t size) {
    SANC_MEMORY_COUNT(); return memset(dst, value, size);
}
SANC_IMPORT_DEF void *SANC_IMPORT_IMPL(memcpy)(void *dst, const void *src, size_t size) {
    SANC_MEMORY_COUNT(); return memcpy(dst, src, size);
}
SANC_IMPORT_DEF void *SANC_IMPORT_IMPL(memmove)(void *dst, const void *src, size_t size) {
    SANC_MEMORY_COUNT(); return memmove(dst, src, size);
}
SANC_IMPORT_DEF int SANC_IMPORT_IMPL(memcmp)(const void *a, const void *b, size_t size) {
    SANC_MEMORY_COUNT(); return memcmp(a, b, size);
}
SANC_IMPORT_DEF size_t SANC_IMPORT_IMPL(strlen)(const char *text) { return strlen(text); }
static uintptr_t sanc_memory_import(const char *name) {
    if (!name) return 0;
    if (!strcmp(name, "8zTFvBIAIN8#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(memset);
    if (!strcmp(name, "Q3VBxCXhUHs#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(memcpy);
    if (!strcmp(name, "+P6FRGH4LfA#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(memmove);
    if (!strcmp(name, "DfivPArhucg#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(memcmp);
    if (!strcmp(name, "j4ViWNHEgww#libc")) return (uintptr_t)SANC_IMPORT_ENTRY(strlen);
    return 0;
}
#endif
