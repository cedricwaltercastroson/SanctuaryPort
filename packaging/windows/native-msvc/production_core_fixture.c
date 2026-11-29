// SPDX-License-Identifier: GPL-2.0-only
/* Test-only endpoints for unrelated modules. Never part of the game target. */
#include "runtime.h"
#define EMPTY_RESOLVER(n) uintptr_t runtime_##n##_resolve(const char *name) { (void)name; return 0; }
#define EMPTY_REPORT(n) void runtime_##n##_report(void) {}
EMPTY_RESOLVER(thread) EMPTY_REPORT(thread)
EMPTY_RESOLVER(content) EMPTY_REPORT(content)
EMPTY_RESOLVER(sema) EMPTY_REPORT(sema)
EMPTY_RESOLVER(rwlock) EMPTY_REPORT(rwlock)
EMPTY_RESOLVER(memory) EMPTY_REPORT(memory)
EMPTY_RESOLVER(kernel)
EMPTY_RESOLVER(net)
EMPTY_RESOLVER(services)
EMPTY_RESOLVER(ajm) EMPTY_REPORT(ajm)
EMPTY_RESOLVER(videodec)
EMPTY_RESOLVER(audio) EMPTY_REPORT(audio)
EMPTY_RESOLVER(pad) EMPTY_REPORT(pad)
EMPTY_RESOLVER(savedata) EMPTY_REPORT(savedata)
EMPTY_RESOLVER(file) EMPTY_REPORT(file)
EMPTY_RESOLVER(extra) EMPTY_REPORT(extra)
EMPTY_RESOLVER(json) EMPTY_REPORT(json)
EMPTY_RESOLVER(ngs2)
uintptr_t sanctuarygpu_resolve(const char *name) { (void)name; return 0; }
