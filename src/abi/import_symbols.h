// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_IMPORT_SYMBOLS_H
#define SANC_IMPORT_SYMBOLS_H
#include <stddef.h>
#include <string.h>
static const struct { const char *nid, *symbol; } import_names[]={
#include "../import_names.inc"
};
/* Symbol name for a scoped NID, or NULL when this eboot/libc never imports it. */
static inline const char *sanc_import_symbol(const char *nid) {
    if (!nid) return NULL;
    for (size_t i=0;i<sizeof(import_names)/sizeof(*import_names);++i)
        if (!strcmp(nid,import_names[i].nid)) return import_names[i].symbol;
    return NULL;
}
#endif
