// SPDX-License-Identifier: GPL-2.0-only
// Compile upstream calendar and clock sources with explicitly mapped ABI entries.
#include <cstdint>
#include <cstddef>
#include <cstring>
extern "C" uintptr_t sanc_native_runtime_resolve(const char *, int);
extern "C" uintptr_t sanc_native_rtc_symbol(const char *);
extern "C" uintptr_t sanc_native_time_resolve(const char *);
static const struct { const char *nid, *symbol; } clock_names[]={
#include "../import_names.inc"
};
extern "C" uintptr_t sanc_native_clock_resolve(const char *name, int is_data) {
    if (!name || is_data) return 0;
    if (uintptr_t entry=sanc_native_time_resolve(name)) return entry;
    for (const auto &item:clock_names)
        if (!std::strcmp(name,item.nid)) return sanc_native_rtc_symbol(item.symbol);
    return 0;
}
extern "C" uintptr_t sanc_native_extended_resolve(const char *name, int is_data) {
    if (!name || is_data) return 0;
    if (uintptr_t entry=sanc_native_runtime_resolve(name,0)) return entry;
    return sanc_native_clock_resolve(name,0);
}
