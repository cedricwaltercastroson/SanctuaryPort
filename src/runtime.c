/* Narrow, explicit PS4 libc contracts. No automatic success stubs. */
#define _CRT_RAND_S
#include "runtime.h"
#include "abi/guest_callbacks.h"
#include "gpu/sanctuarygpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef SANC_NATIVE_PRODUCTION
#include "abi/native_wait.h"
#include "abi/abi_import.h"
#define CORE_LOCK SancWaitMutex
#define CORE_LOCK_INIT SANC_WAIT_MUTEX_INIT
#define CORE_ACQUIRE sanc_wait_lock
#define CORE_RELEASE sanc_wait_unlock
#define CORE_DEF SANC_IMPORT_DEF
#define CORE_IMPL(n) SANC_IMPORT_IMPL(n)
#define CORE_ENTRY(n) SANC_IMPORT_ENTRY(n)
#define CORE_NORETURN
#ifdef _WIN32
#define CORE_COUNTER size_t
#define CORE_READ(v) ((size_t)InterlockedCompareExchange64((volatile LONG64 *)&(v),0,0))
#define CORE_COUNT(v) InterlockedIncrement64((volatile LONG64 *)&(v))
#else
#include <stdatomic.h>
#define CORE_COUNTER _Atomic size_t
#define CORE_READ(v) atomic_load_explicit(&(v),memory_order_relaxed)
#define CORE_COUNT(v) atomic_fetch_add_explicit(&(v),1,memory_order_relaxed)
#endif
/* These pointers are stored, never called through their host C type. */
typedef void (*GuestCallback)(void);
typedef void (*GuestArgCallback)(void *);
SANC_IMPORT_DECLARE(atexit)
SANC_IMPORT_DECLARE(cxa_atexit)
SANC_IMPORT_DECLARE(finalize)
SANC_IMPORT_DECLARE(stack_fail)
SANC_IMPORT_DECLARE(libc_exit)
#else
#include <stdatomic.h>
#include <sched.h>
#include <pthread.h>
#define CORE_LOCK pthread_mutex_t
#define CORE_LOCK_INIT PTHREAD_MUTEX_INITIALIZER
#define CORE_ACQUIRE pthread_mutex_lock
#define CORE_RELEASE pthread_mutex_unlock
#define CORE_DEF static ABI
#define CORE_IMPL(n) guest_##n
#define CORE_ENTRY(n) guest_##n
#define CORE_NORETURN __attribute__((noreturn))
#define CORE_COUNTER _Atomic size_t
#define CORE_READ(v) ((size_t)(v))
#define CORE_COUNT(v) atomic_fetch_add_explicit(&(v),1,memory_order_relaxed)
typedef void (ABI *GuestArgCallback)(void *);
#endif

typedef struct {
    union { GuestCallback plain; GuestArgCallback with_arg; } callback;
    void *argument, *dso;
    int with_arg, active;
} ExitHandler;
static ExitHandler *handlers;
static size_t handler_count, handler_capacity, calls_init, calls_atexit, calls_cxa;
static uint64_t capabilities;
static CORE_COUNTER guards_acquired, guards_released;
static uint64_t stack_canary;
static CORE_COUNTER memory_calls;
#include "abi/tls_imports.h"
#include "abi/process_imports.h"

void runtime_start(uint64_t flags) {
    capabilities = flags;
    if (!(flags & 1)) return;
#ifdef _WIN32
    unsigned int halves[2];
    if (rand_s(&halves[0]) || rand_s(&halves[1])) { fputs("Cannot initialize stack canary\n", stderr); exit(1); }
    memcpy(&stack_canary, halves, sizeof(stack_canary));
#else
    FILE *random = fopen("/dev/urandom", "rb");
    if (!random || fread(&stack_canary, sizeof(stack_canary), 1, random) != 1) {
        fputs("Cannot initialize stack canary\n", stderr); exit(1);
    }
    fclose(random);
#endif
    stack_canary &= ~UINT64_C(255);
}
static void (*report_hook)(void); /* loader extras (ISA site counts) */
void runtime_report(void) {
    printf("Runtime: _init_env=%zu, atexit=%zu, __cxa_atexit=%zu, registered handlers=%zu\n",
           calls_init, calls_atexit, calls_cxa, handler_count);
    printf("Runtime: static guards acquired=%zu, released=%zu\n", CORE_READ(guards_acquired), CORE_READ(guards_released));
    runtime_thread_report();
    runtime_mutex_report();
    runtime_rwlock_report();
    runtime_sema_report();
    runtime_content_report();
    runtime_memory_report();
    runtime_ajm_report();
    runtime_audio_report();
    runtime_pad_report();
    runtime_savedata_report();
    runtime_file_report();
    runtime_extra_report();
    runtime_json_report();
    printf("Runtime: memory operations=%zu\n", CORE_READ(memory_calls));
    if (report_hook) report_hook();
}
void runtime_set_report_hook(void (*hook)(void)) { report_hook = hook; }
static CORE_LOCK handler_lock = CORE_LOCK_INIT;
static int register_handler(ExitHandler value) {
    CORE_ACQUIRE(&handler_lock);
    if (handler_count == handler_capacity) {
        size_t capacity = handler_capacity ? handler_capacity * 2 : 64;
        ExitHandler *next = capacity > 1024 * 1024 ? NULL : realloc(handlers, capacity * sizeof(*handlers));
        if (!next) { CORE_RELEASE(&handler_lock); return -1; }
        handlers = next; handler_capacity = capacity;
    }
    value.active = 1; handlers[handler_count++] = value;
    CORE_RELEASE(&handler_lock);
    return 0;
}
CORE_DEF int CORE_IMPL(atexit)(GuestCallback callback) {
    if (!callback) return -1;
    ++calls_atexit;
    return register_handler((ExitHandler){.callback.plain=callback});
}
CORE_DEF int CORE_IMPL(cxa_atexit)(GuestArgCallback callback, void *argument, void *dso) {
    if (!callback) return -1;
    ++calls_cxa;
    return register_handler((ExitHandler){.callback.with_arg=callback, .argument=argument, .dso=dso, .with_arg=1});
}
void runtime_finalize(void *dso) {
    /* Mark before invoking: repeated or recursive finalization cannot run twice.
       Restart at the end to include handlers registered by a destructor. */
    for (;;) {
        CORE_ACQUIRE(&handler_lock);
        size_t i = handler_count;
        while (i && (!handlers[i-1].active || (dso && handlers[i-1].dso != dso))) --i;
        if (!i) { CORE_RELEASE(&handler_lock); return; }
        ExitHandler handler = handlers[i-1]; handlers[i-1].active = 0;
        CORE_RELEASE(&handler_lock);
        if (handler.with_arg) SANC_CALL_ARG(handler.callback.with_arg, handler.argument);
        else SANC_CALL_PLAIN(handler.callback.plain);
    }
}
CORE_DEF void CORE_IMPL(finalize)(void *dso) { runtime_finalize(dso); }
#include "abi/guard_imports.h"
CORE_DEF CORE_NORETURN void CORE_IMPL(stack_fail)(void) {
    fputs("STOP: guest stack protector detected corruption\n", stderr);
    exit(22);
}
#define SANC_MEMORY_COUNT() CORE_COUNT(memory_calls)
#include "abi/memory_imports.h"
#undef SANC_MEMORY_COUNT
CORE_DEF CORE_NORETURN void CORE_IMPL(libc_exit)(int status) {
    printf("Runtime: guest requested exit(%d)\n", status);
    runtime_finalize(NULL);
    runtime_report();
    exit(status);
}
/* Imports are spelled NID#library by link_modules.py, the same for every game. libScePosix
 * exports libkernel's symbols with the same contracts, so both share the libkernel key. */
static const char *canonical_name(const char *name, char out[128]) {
    if (!name) return "";
    const char *posix=strstr(name,"#libScePosix");
    if (!posix || posix[12] || posix-name>100) return name;
    snprintf(out,128,"%.*s#libkernel",(int)(posix-name),name);
    return out;
}
uintptr_t runtime_resolve(const char *name, int is_data) {
    if (!name || !(capabilities & 1)) return 0;
    char canonical[128];
    name=canonical_name(name,canonical);
    if (is_data) {
        static int32_t need_libc_internal = 1; /* SDK marker variable referenced by Fios2 */
        if (!strcmp(name, "f7uOxY9mM1U#libkernel")) return (uintptr_t)&stack_canary;
        if (!strcmp(name, "ZT4ODD2Ts9o#libSceLibcInternal")) return (uintptr_t)&need_libc_internal;
        static const char *progname = "eboot.bin";
        if (!strcmp(name, "djxxOmW6-aw#libkernel")) return (uintptr_t)&progname;
        return 0;
    }
    /* Exact imports; the suffix is the exporting library. */
    uintptr_t process = sanc_process_import(name);
    if (process) return process;
    if (!strcmp(name, "8G2LB+A3rzg#libc")) return (uintptr_t)CORE_ENTRY(atexit);
    if (!strcmp(name, "tsvEmnenz48#libc")) return (uintptr_t)CORE_ENTRY(cxa_atexit);
    if (!strcmp(name, "uMei1W9uyNo#libc")) return (uintptr_t)CORE_ENTRY(libc_exit);
    /* Not imported by the current eboot, exposed for ABI tests/future use. */
    if (!strcmp(name, "H2e8t5ScQGc#libc")) return (uintptr_t)CORE_ENTRY(finalize);
    uintptr_t guard = sanc_guard_import(name);
    if (guard) return guard;
    if (!strcmp(name, "Ou3iL1abvng#libkernel")) return (uintptr_t)CORE_ENTRY(stack_fail);
    uintptr_t libc_memory = sanc_memory_import(name);
    if (libc_memory) return libc_memory;
    uintptr_t tls = sanc_tls_import(name);
    if (tls) return tls;
    uintptr_t mutex = runtime_mutex_resolve(name);
    if (mutex) return mutex;
    uintptr_t thread = runtime_thread_resolve(name);
    if (thread) return thread;
    uintptr_t content=runtime_content_resolve(name);
    if (content) return content;
    uintptr_t timer = runtime_time_resolve(name);
    if (timer) return timer;
    uintptr_t sema = runtime_sema_resolve(name);
    if (sema) return sema;
    uintptr_t rwlock = runtime_rwlock_resolve(name);
    if (rwlock) return rwlock;
    uintptr_t memory = runtime_memory_resolve(name);
    if (memory) return memory;
    uintptr_t kernel = runtime_kernel_resolve(name);
    if (kernel) return kernel;
    uintptr_t net = runtime_net_resolve(name); /* SANCTUARY_LAN=1 only */
    if (net) return net;
    uintptr_t services = runtime_services_resolve(name);
    if (services) return services;
    uintptr_t ajm = runtime_ajm_resolve(name);
    if (ajm) return ajm;
    uintptr_t videodec = runtime_videodec_resolve(name);
    if (videodec) return videodec;
    uintptr_t audio = runtime_audio_resolve(name);
    if (audio) return audio;
    uintptr_t pad = runtime_pad_resolve(name);
    if (pad) return pad;
    uintptr_t rtc = runtime_rtc_resolve(name);
    if (rtc) return rtc;
    uintptr_t save = runtime_savedata_resolve(name);
    if (save) return save;
    uintptr_t file = runtime_file_resolve(name);
    if (file) return file;
    uintptr_t extra = runtime_extra_resolve(name);
    if (extra) return extra;
    uintptr_t json = runtime_json_resolve(name);
    if (json) return json;
    uintptr_t ngs2 = runtime_ngs2_resolve(name);
    if (ngs2) return ngs2;
    return sanctuarygpu_resolve(name);
}
#include "abi/import_symbols.h"
const char *runtime_symbol(const char *nid) { return sanc_import_symbol(nid); }
/* Same symbol name means same contract whether imported from libkernel or
 * libScePosix, so newer modules resolve by name through runtime_symbol. */
uintptr_t runtime_lookup(const RuntimeExport *table,size_t count,const char *nid) {
    const char *symbol=runtime_symbol(nid);
    if (!symbol) return 0;
    for (size_t i=0;i<count;++i) if (!strcmp(symbol,table[i].name)) return (uintptr_t)table[i].function;
    return 0;
}
const char *runtime_import_name(const char *name) {
    char canonical[128];
    const char *symbol=runtime_symbol(canonical_name(name,canonical));
    return symbol ? symbol : "name not resolved; see analysis.json import_name_hints";
}
