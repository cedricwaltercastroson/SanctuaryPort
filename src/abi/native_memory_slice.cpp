// SPDX-License-Identifier: GPL-2.0-only
// Experimental MSVC runtime slice, NOT a replacement for the full runtime resolver.
#include <atomic>
#include <cstdint>
#include <cstddef>
#define SANC_NATIVE_ABI_SLICE 1
#include "guest_callbacks.h"
static std::atomic_size_t memory_calls{0};
#define SANC_MEMORY_COUNT() (memory_calls.fetch_add(1, std::memory_order_relaxed))
#include "memory_imports.h"
#undef SANC_MEMORY_COUNT
static size_t calls_init=0;
#include "process_imports.h"
#include "tls_imports.h"
static std::atomic_size_t guards_acquired{0}, guards_released{0};
#include "guard_imports.h"
extern "C" size_t sanc_native_guards_acquired(void) { return guards_acquired.load(); }
extern "C" size_t sanc_native_guards_released(void) { return guards_released.load(); }
extern "C" uintptr_t sanc_native_sync_resolve(const char *name, int is_data) {
    if (is_data) return 0;
    uintptr_t tls = sanc_tls_import(name);
    return tls ? tls : sanc_guard_import(name);
}
extern "C" uintptr_t sanc_native_process_resolve(const char *name, int is_data) {
    return is_data ? 0 : sanc_process_import(name);
}
extern "C" size_t sanc_native_init_count(void) { return calls_init; }
// Unified experimental resolver, not the full production runtime_resolve.
extern "C" uintptr_t sanc_native_runtime_resolve(const char *name, int is_data) {
    if (is_data) return 0;
    uintptr_t memory = sanc_memory_import(name);
    if (memory) return memory;
    uintptr_t process = sanc_process_import(name);
    return process ? process : sanc_native_sync_resolve(name,0);
}
extern "C" uintptr_t sanc_native_memory_resolve(const char *name, int is_data) {
    return is_data ? 0 : sanc_memory_import(name);
}
extern "C" size_t sanc_native_memory_count(void) {
    return memory_calls.load(std::memory_order_relaxed);
}
extern "C" void sanc_native_finalize_callback(uintptr_t address, void *argument, int with_arg) {
    if (!address) return;
    if (with_arg) SANC_CALL_ARG(address, argument);
    else SANC_CALL_PLAIN(address);
}
