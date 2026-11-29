/* Guest threads on host pthreads. Each guest thread owns a FreeBSD-style TCB
 * (variant II: static TLS below the TCB). The loader rewrites the eboot's
 * `mov rax, fs:[0]` into `mov rax, gs:[0]`, so GS base = guest TCB while glibc
 * keeps FS. Priorities/affinity are recorded, not enforced by a PS4 scheduler.
 * Windows: GS is the TEB and cannot be moved. The guest TCB lives in a TLS slot of the TEB
 * instead, and the loader rewrites the load to `mov rax, gs:[0x1480+8*slot]` (TlsSlots),
 * the same 9-byte instruction with another displacement. */
#define _GNU_SOURCE
#include "runtime.h"
#ifdef SANC_NATIVE_THREAD
#include "abi/native_module.h"
#include "abi/native_guest_call.h"
#include "abi/native_wait.h"
#define THREAD_DEF SANC_MODULE_DEF
#define THREAD_IMPL(n) sanc_host_thread_##n
#define THREAD_ENTRY(n) sanc_guest_thread_##n
#define SANC_EXPORT(n, count) void sanc_guest_thread_##n(void);
#include "abi/thread_exports.inc"
#undef SANC_EXPORT
#if defined(_MSC_VER) && !defined(__clang__)
#define THREAD_NORETURN __declspec(noreturn)
#define THREAD_TLS __declspec(thread)
#else
#define THREAD_NORETURN __attribute__((noreturn))
#define THREAD_TLS _Thread_local
#endif
#else
#define THREAD_DEF static ABI
#define THREAD_IMPL(n) n
#define THREAD_ENTRY(n) n
#define THREAD_NORETURN __attribute__((noreturn))
#define THREAD_TLS _Thread_local
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(SANC_NATIVE_THREAD) && defined(_WIN32)
#include <process.h>
#include <malloc.h>
#include <windows.h>
#include <intrin.h>
#define NATIVE_WIN_THREAD 1
#else
#include <pthread.h>
#include <sched.h>
#endif
#include <setjmp.h>
#include <errno.h>
#ifndef NATIVE_WIN_THREAD
#include <unistd.h>
#endif
#ifdef _WIN32
#include <windows.h>
#include "abi/win_guest_tls.h"
#else
#include <sys/syscall.h>
#include <sys/mman.h>
#include <asm/prctl.h>
#endif
#define ERR(n) ((int32_t)(UINT32_C(0x80020000)|(n)))
#define ATTR_MAGIC UINT32_C(0x41545452)
#define STACK_MARGIN (256*1024)
#define MIN_STACK (64*1024)
#define DEFAULT_STACK (1024*1024)
#define DEFAULT_PRIO 700

#ifdef SANC_NATIVE_THREAD
typedef void *GuestEntry; /* opaque guest address, never called as a Win64 function */
#else
typedef void *(ABI *GuestEntry)(void *);
#endif
typedef struct ThreadAttr {
    uint32_t magic;
    int detached, policy, prio, inherit;
    uint64_t stack, guard, affinity;
    struct ThreadAttr *next;
} ThreadAttr;
typedef struct GuestThread {
    /* Guest-visible TCB is allocated separately; this is the ScePthread handle. */
    uint64_t *tcb;
    unsigned char *tls_block;
#ifdef NATIVE_WIN_THREAD
    HANDLE host;
    sanctuary_jmp_buf *active_exit;
#else
    pthread_t host;
#endif
    GuestEntry entry;
    void *argument, *result;
    ThreadAttr attr;
    char name[32];
    int detached, finished, joined, host_owned;
#ifdef _WIN32
    sanctuary_jmp_buf exit_jump; /* no SEH unwinding through guest frames */
#else
    jmp_buf exit_jump;
#endif
    struct GuestThread *next;
} GuestThread;

#ifdef SANC_NATIVE_THREAD
static SancWaitMutex lock=SANC_WAIT_MUTEX_INIT;
#define thread_lock sanc_wait_lock
#define thread_unlock sanc_wait_unlock
#else
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
#define thread_lock pthread_mutex_lock
#define thread_unlock pthread_mutex_unlock
#endif
static ThreadAttr *attributes;
static GuestThread *threads;
static THREAD_TLS GuestThread *current;
static THREAD_TLS int32_t guest_errno;
static const unsigned char *tls_template;
static uint64_t tls_filesz, tls_memsz, tls_align=16;
static size_t created, joined_count, exited;

void runtime_set_main_tls(const void *data,uint64_t filesz,uint64_t memsz,uint64_t align) {
    tls_template=data; tls_filesz=filesz; tls_memsz=memsz; tls_align=align ? align : 16;
}
static uint64_t tls_offset(void) { return (tls_memsz+tls_align-1)&~(tls_align-1); }
#ifdef _WIN32
/* TEB TlsSlots[64] start at gs:0x1480; slots 64+ live elsewhere and cannot be used. */
uint32_t runtime_thread_tcb_offset(void) { return sanc_guest_tcb_offset(); }
static void set_gs(void *base) { sanc_guest_tcb_set(base); }
#define tls_block_alloc(size) _aligned_malloc(size,64)
#else
static void set_gs(void *base) {
    if (syscall(SYS_arch_prctl,ARCH_SET_GS,(unsigned long)base)) { perror("STOP: arch_prctl(ARCH_SET_GS)"); exit(21); }
}
#define tls_block_alloc(size) aligned_alloc(64,size)
#endif
/* Build TCB/static TLS for the calling host thread and point GS at it. */
static void attach(GuestThread *t) {
    uint64_t offset=tls_offset();
    size_t total=offset+256;
    unsigned char *block=tls_block_alloc((total+63)&~(size_t)63);
    if (!block) { fputs("Cannot allocate guest TLS\n",stderr); exit(1); }
    memset(block,0,total);
    if (tls_filesz) memcpy(block,tls_template,tls_filesz);
    uint64_t *tcb=(uint64_t *)(block+offset);
    static uint64_t dtv[3];
    tcb[0]=(uint64_t)(uintptr_t)tcb;         /* tcb_self */
    tcb[1]=(uint64_t)(uintptr_t)dtv;         /* tcb_dtv (static module only) */
    tcb[2]=(uint64_t)(uintptr_t)t;           /* tcb_thread */
    t->tls_block=block; t->tcb=tcb;
    set_gs(tcb);
    current=t;
}
static GuestThread *new_thread(void) {
    GuestThread *t=calloc(1,sizeof(*t));
    if (!t) return NULL;
    t->attr=(ThreadAttr){.magic=ATTR_MAGIC,.policy=1,.prio=DEFAULT_PRIO,.stack=DEFAULT_STACK,.affinity=0x7f};
    return t;
}
static void publish(GuestThread *t) {
    thread_lock(&lock); t->next=threads; threads=t; thread_unlock(&lock);
}
/* Host threads that call into guest code without being created by the guest
 * (the main thread, test threads) get a record on first use. */
GuestThread *runtime_thread_current(void) {
    if (current) return current;
    GuestThread *t=new_thread();
    if (!t) { fputs("Cannot allocate guest thread\n",stderr); exit(1); }
#ifndef NATIVE_WIN_THREAD
    t->host=pthread_self();
#endif
    t->host_owned=1;
    snprintf(t->name,sizeof(t->name),"host");
    attach(t); publish(t);
    return t;
}
/* Host threads that call guest code (HLE decoders invoking guest callbacks) need
 * a TCB/TLS like guest threads; the record lives until process exit. */
void runtime_thread_attach_host(const char *name) {
    GuestThread *t=runtime_thread_current();
    snprintf(t->name,sizeof(t->name),"%s",name ? name : "host");
}
/* Guest threads, the main one included, start with the PS4's FPU state: MXCSR 0x9fc0 (flush to
 * zero, denormals are zero) and the x87 control word 0x037f. The host default is 0x1f80.
 * SANCTUARY_GUEST_MXCSR=<hex> picks another value; SANCTUARY_GUEST_MXCSR=1f80 restores the host default. */
static void set_guest_fpu(void) {
    unsigned value=0x9fc0;
    const char *env=getenv("SANCTUARY_GUEST_MXCSR");
    if (env) value=(unsigned)strtoul(env,NULL,16);
    if (!value) return;
    uint32_t mxcsr=value;
    uint16_t fpucw=0x037f;
#ifdef NATIVE_WIN_THREAD
    extern void sanc_thread_fpu(uint32_t, uint16_t);
    sanc_thread_fpu(mxcsr,fpucw);
#else
    __asm__ volatile("ldmxcsr %0" : : "m"(mxcsr));
    __asm__ volatile("fldcw %0" : : "m"(fpucw));
#endif
}
void runtime_thread_attach_main(void) {
    GuestThread *t=runtime_thread_current();
    snprintf(t->name,sizeof(t->name),"main");
    set_guest_fpu();
}
static GuestThread *find_thread(void *handle) {
    GuestThread *found=NULL;
    thread_lock(&lock);
    for (GuestThread *t=threads;t;t=t->next) if (t==handle) { found=t; break; }
    thread_unlock(&lock);
    return found;
}
static ThreadAttr *find_attr(ThreadAttr **slot) {
    if (!slot || !*slot) return NULL;
    ThreadAttr *found=NULL;
    thread_lock(&lock);
    for (ThreadAttr *a=attributes;a;a=a->next) if (a==*slot && a->magic==ATTR_MAGIC) { found=a; break; }
    thread_unlock(&lock);
    return found;
}

const char *runtime_thread_name(void *handle) {
    GuestThread *t=find_thread(handle);
    return t ? t->name : NULL;
}
THREAD_DEF void *THREAD_IMPL(thread_self)(void) { return runtime_thread_current(); }
THREAD_DEF int32_t *THREAD_IMPL(guest_error)(void) { return &guest_errno; }
int32_t *runtime_errno(void) { return &guest_errno; }

THREAD_DEF int32_t THREAD_IMPL(attr_init)(ThreadAttr **out) {
    if (!out) return ERR(22);
    ThreadAttr *a=calloc(1,sizeof(*a));
    if (!a) return ERR(12);
    *a=(ThreadAttr){.magic=ATTR_MAGIC,.policy=1,.prio=DEFAULT_PRIO,.inherit=4,.stack=DEFAULT_STACK,.guard=4096,.affinity=0x7f};
    thread_lock(&lock); a->next=attributes; attributes=a; thread_unlock(&lock);
    *out=a; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_destroy)(ThreadAttr **slot) {
    ThreadAttr *a=find_attr(slot);
    if (!a) return ERR(22);
    thread_lock(&lock);
    ThreadAttr **link=&attributes;
    while (*link!=a) link=&(*link)->next;
    *link=a->next; a->magic=0;
    thread_unlock(&lock);
    free(a); *slot=NULL; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_get)(void *thread,ThreadAttr **out) {
    ThreadAttr *a=find_attr(out);
    if (!a || !thread) return ERR(22);
    GuestThread *t=find_thread(thread);
    if (!t) return ERR(3);
    ThreadAttr *next=a->next;
    *a=t->attr; a->magic=ATTR_MAGIC; a->next=next;
    a->detached=t->detached;
    return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_stack)(ThreadAttr **slot,uint64_t size) {
    ThreadAttr *a=find_attr(slot);
    if (!a || size<16384) return ERR(22);
    a->stack=size; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_get_stack)(ThreadAttr **slot,uint64_t *size) {
    ThreadAttr *a=find_attr(slot);
    if (!a || !size) return ERR(22);
    *size=a->stack; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_detach)(ThreadAttr **slot,int state) {
    ThreadAttr *a=find_attr(slot);
    if (!a || (state!=0 && state!=1)) return ERR(22);
    a->detached=state; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_get_detach)(ThreadAttr **slot,int *state) {
    ThreadAttr *a=find_attr(slot);
    if (!a || !state) return ERR(22);
    *state=a->detached; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_policy)(ThreadAttr **slot,int policy) {
    ThreadAttr *a=find_attr(slot);
    if (!a || policy<1 || policy>3) return ERR(22);
    a->policy=policy; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_inherit)(ThreadAttr **slot,int inherit) {
    ThreadAttr *a=find_attr(slot);
    if (!a || (inherit!=0 && inherit!=4)) return ERR(22);
    a->inherit=inherit; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_param)(ThreadAttr **slot,const int *param) {
    ThreadAttr *a=find_attr(slot);
    if (!a || !param) return ERR(22);
    a->prio=*param; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_get_param)(ThreadAttr **slot,int *param) {
    ThreadAttr *a=find_attr(slot);
    if (!a || !param) return ERR(22);
    *param=a->prio; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_affinity)(ThreadAttr **slot,uint64_t mask) {
    ThreadAttr *a=find_attr(slot);
    if (!a) return ERR(22);
    a->affinity=mask; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_affinity)(ThreadAttr **slot,uint64_t *mask) {
    ThreadAttr *a=find_attr(slot);
    if (!a || !mask) return ERR(22);
    *mask=a->affinity; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(attr_set_guard)(ThreadAttr **slot,uint64_t size) {
    ThreadAttr *a=find_attr(slot);
    if (!a) return ERR(22);
    a->guard=size; return 0;
}

/* Linux thread names hold 15 characters; longer ones would be rejected. */
static void set_host_name(const char *name) {
#ifdef NATIVE_WIN_THREAD
    wchar_t wide[32];
    if (MultiByteToWideChar(CP_UTF8,0,name,-1,wide,32)) SetThreadDescription(GetCurrentThread(),wide);
#else
    char host[16]={0};
    memcpy(host,name,strnlen(name,sizeof(host)-1));
    pthread_setname_np(pthread_self(),host);
#endif
}
#ifdef NATIVE_WIN_THREAD
/* The returns-twice boundary stays in MASM; C never calls custom setjmp. */
extern int sanc_recovery_invoke(void (*callback)(unsigned long long *,void *),void *);
static void guest_thread_body(unsigned long long *buffer,void *arg) {
    GuestThread *t=arg;
    t->active_exit=(sanctuary_jmp_buf *)buffer;
    t->result=(void *)(uintptr_t)sanc_guest_call3((uintptr_t)t->entry,(uintptr_t)t->argument,0,0);
}
static unsigned __stdcall host_start_win(void *arg) {
    GuestThread *t=arg;
    attach(t);
    set_host_name(t->name);
    set_guest_fpu();
    sanc_recovery_invoke(guest_thread_body,t);
    t->active_exit=NULL;
    runtime_thread_keys_cleanup();
    set_gs(NULL);
    current=NULL;
    thread_lock(&lock); t->finished=1; ++exited; thread_unlock(&lock);
    return 0;
}
#else
#ifdef _WIN32
#define exit_setjmp(t) sanctuary_setjmp((t)->exit_jump)
#define exit_longjmp(t) sanctuary_longjmp((t)->exit_jump,1)
#else
#define exit_setjmp(t) setjmp((t)->exit_jump)
#define exit_longjmp(t) longjmp((t)->exit_jump,1)
#endif
static void *host_start(void *p) {
    GuestThread *t=p;
    attach(t);
    set_host_name(t->name);
    set_guest_fpu();
    if (!exit_setjmp(t)) {
#ifdef SANC_NATIVE_THREAD
        t->result=(void *)(uintptr_t)sanc_guest_call3((uintptr_t)t->entry,(uintptr_t)t->argument,0,0);
#else
        t->result=t->entry(t->argument);
#endif
    }
    runtime_thread_keys_cleanup();
    thread_lock(&lock); t->finished=1; ++exited; thread_unlock(&lock);
    return t->result;
}
#endif
static int32_t create(GuestThread **out,ThreadAttr **attr_slot,GuestEntry entry,void *argument,const char *name) {
    if (!out || !entry) return ERR(22);
    ThreadAttr *a=NULL;
    if (attr_slot && !(a=find_attr(attr_slot))) return ERR(22);
    GuestThread *t=new_thread();
    if (!t) return ERR(12);
    if (a) { t->attr=*a; t->attr.next=NULL; }
    t->entry=entry; t->argument=argument; t->detached=t->attr.detached;
    snprintf(t->name,sizeof(t->name),"%s",name ? name : "guest");
    uint64_t stack=t->attr.stack<MIN_STACK ? MIN_STACK : t->attr.stack;
    /* Stacks below 1 TiB as on PS4; guest code may pack stack addresses. */
    if (stack>SIZE_MAX-STACK_MARGIN) { free(t); return ERR(22); }
    size_t stack_bytes=(size_t)stack+STACK_MARGIN;
#ifdef NATIVE_WIN_THREAD
    /* Commit the stack, not just reserve it; guest code has no Win64 probes. */
    if (stack_bytes>UINT32_MAX) { free(t); return ERR(22); }
    t->host=(HANDLE)_beginthreadex(NULL,(unsigned)stack_bytes,host_start_win,t,CREATE_SUSPENDED,NULL);
    if (!t->host) { free(t); return ERR(35); }
    publish(t);
    *out=t;
    thread_lock(&lock);
    if (ResumeThread(t->host)==(DWORD)-1) { fputs("STOP: ResumeThread failed\n",stderr); exit(21); }
    if (t->detached) { CloseHandle(t->host); t->host=NULL; }
    ++created;
    thread_unlock(&lock);
#else
    pthread_attr_t host;
    pthread_attr_init(&host);
#ifdef _WIN32
    /* Windows places the stack itself (low: no high-entropy ASLR) and commits all of it:
     * guest code has no stack probes and would step over the guard page. */
    pthread_attr_setstacksize(&host,stack_bytes);
#else
    void *stack_memory=runtime_low_map(stack_bytes,PROT_READ|PROT_WRITE);
    if (stack_memory) pthread_attr_setstack(&host,stack_memory,stack_bytes);
    else pthread_attr_setstacksize(&host,stack_bytes);
#endif
    publish(t);
    /* Publish the handle before the thread can run and inspect itself. */
    *out=t;
    int e=pthread_create(&t->host,&host,host_start,t);
    pthread_attr_destroy(&host);
    if (e) { fprintf(stderr,"STOP: host pthread_create failed: %d\n",e); exit(21); }
    if (t->detached) pthread_detach(t->host);
    thread_lock(&lock); ++created; thread_unlock(&lock);
#endif
    printf("Runtime: guest thread '%s' created (stack=%llu, prio=%d)\n",t->name,(unsigned long long)stack,t->attr.prio);
    return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_create)(GuestThread **out,ThreadAttr **attr,GuestEntry entry,void *argument,const char *name) {
    return create(out,attr,entry,argument,name);
}
THREAD_DEF int32_t THREAD_IMPL(thread_join)(GuestThread *t,void **result) {
    if (!find_thread(t) || t->host_owned) return ERR(3);
    if (t==current) return ERR(11);
#ifdef NATIVE_WIN_THREAD
    thread_lock(&lock);
    if (t->detached || t->joined) { thread_unlock(&lock); return ERR(22); }
    t->joined=1;
    HANDLE host=t->host;
    thread_unlock(&lock);
    if (WaitForSingleObject(host,INFINITE)!=WAIT_OBJECT_0) { fputs("STOP: thread join failed\n",stderr); exit(21); }
    thread_lock(&lock); CloseHandle(host); t->host=NULL; thread_unlock(&lock);
#else
    if (t->detached || t->joined) return ERR(22);
    t->joined=1;
    void *value=NULL;
    int e=pthread_join(t->host,&value);
    if (e) { fprintf(stderr,"STOP: host pthread_join failed: %d\n",e); exit(21); }
#endif
    if (result) *result=t->result;
    thread_lock(&lock); ++joined_count; thread_unlock(&lock);
    return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_detach)(GuestThread *t) {
    if (!find_thread(t)) return ERR(3);
#ifdef NATIVE_WIN_THREAD
    thread_lock(&lock);
    if (t->detached || t->joined || t->host_owned) { thread_unlock(&lock); return ERR(22); }
    t->detached=1;
    if (t->host) { CloseHandle(t->host); t->host=NULL; }
    thread_unlock(&lock);
#else
    if (t->detached) return ERR(22);
    t->detached=1;
    if (!t->host_owned) pthread_detach(t->host);
#endif
    return 0;
}
THREAD_DEF THREAD_NORETURN void THREAD_IMPL(thread_exit)(void *value) {
    GuestThread *t=runtime_thread_current();
    if (t->host_owned) { fputs("STOP: pthread_exit on host-owned/main thread\n",stderr); exit(21); }
    t->result=value;
    /* No host unwinder: guest frames have no registered FDEs. */
#ifdef NATIVE_WIN_THREAD
    if (!t->active_exit) { fputs("STOP: pthread_exit outside guest entry\n",stderr); exit(21); }
    sanctuary_longjmp(*t->active_exit,1);
#else
    exit_longjmp(t);
#endif
}
THREAD_DEF int32_t THREAD_IMPL(thread_yield)(void) {
#ifdef NATIVE_WIN_THREAD
    SwitchToThread();
#else
    sched_yield();
#endif
    return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_get_prio)(GuestThread *t,int *prio) {
    if (!find_thread(t)) return ERR(3);
    if (!prio) return ERR(22);
    *prio=t->attr.prio; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_set_prio)(GuestThread *t,int prio) {
    if (!find_thread(t)) return ERR(3);
    t->attr.prio=prio; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_set_affinity)(GuestThread *t,uint64_t mask) {
    if (!find_thread(t)) return ERR(3);
    t->attr.affinity=mask; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_get_affinity)(GuestThread *t,uint64_t *mask) {
    if (!find_thread(t)) return ERR(3);
    if (!mask) return ERR(22);
    *mask=t->attr.affinity; return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_rename)(GuestThread *t,const char *name) {
    if (!find_thread(t)) return ERR(3);
    if (!name) return ERR(22);
    snprintf(t->name,sizeof(t->name),"%s",name);
    if (t==current) set_host_name(t->name);
    return 0;
}
THREAD_DEF int32_t THREAD_IMPL(thread_equal)(GuestThread *a,GuestThread *b) { return a==b; }

/* POSIX (libScePosix) variants return positive errno values. */
static int32_t posix(int32_t r) { return r ? (int32_t)((uint32_t)r&0xffff) : 0; }
THREAD_DEF int32_t THREAD_IMPL(posix_attr_init)(ThreadAttr **a) { return posix(THREAD_IMPL(attr_init)(a)); }
THREAD_DEF int32_t THREAD_IMPL(posix_attr_destroy)(ThreadAttr **a) { return posix(THREAD_IMPL(attr_destroy)(a)); }
THREAD_DEF int32_t THREAD_IMPL(posix_attr_set_detach)(ThreadAttr **a,int s) { return posix(THREAD_IMPL(attr_set_detach)(a,s)); }
THREAD_DEF int32_t THREAD_IMPL(posix_attr_set_stack)(ThreadAttr **a,uint64_t s) { return posix(THREAD_IMPL(attr_set_stack)(a,s)); }
THREAD_DEF int32_t THREAD_IMPL(posix_attr_set_param)(ThreadAttr **a,const int *p) { return posix(THREAD_IMPL(attr_set_param)(a,p)); }
THREAD_DEF int32_t THREAD_IMPL(posix_create)(GuestThread **t,ThreadAttr **a,GuestEntry e,void *arg) { return posix(create(t,a,e,arg,"posix")); }
THREAD_DEF int32_t THREAD_IMPL(posix_create_name)(GuestThread **t,ThreadAttr **a,GuestEntry e,void *arg,const char *name) { return posix(create(t,a,e,arg,name)); }
THREAD_DEF int32_t THREAD_IMPL(posix_join)(GuestThread *t,void **r) { return posix(THREAD_IMPL(thread_join)(t,r)); }

uintptr_t runtime_thread_resolve(const char *name) {
    static const struct { const char *nid; void *fn; } table[]={
        {"aI+OeCz8xrQ#libkernel",THREAD_ENTRY(thread_self)}, {"EotR8a3ASf4#libkernel",THREAD_ENTRY(thread_self)},
        {"9BcDykPmo1I#libkernel",THREAD_ENTRY(guest_error)},
        {"nsYoNRywwNg#libkernel",THREAD_ENTRY(attr_init)}, {"62KCwEMmzcM#libkernel",THREAD_ENTRY(attr_destroy)},
        {"x1X76arYMxU#libkernel",THREAD_ENTRY(attr_get)}, {"8+s5BzZjxSg#libkernel",THREAD_ENTRY(attr_affinity)},
        {"UTXzJbWhhTE#libkernel",THREAD_ENTRY(attr_set_stack)}, {"-Wreprtu0Qs#libkernel",THREAD_ENTRY(attr_set_detach)},
        {"4+h9EzwKF4I#libkernel",THREAD_ENTRY(attr_set_policy)}, {"DzES9hQF4f4#libkernel",THREAD_ENTRY(attr_set_param)},
        {"3qxgM4ezETA#libkernel",THREAD_ENTRY(attr_set_affinity)}, {"eXbUSpEaTsA#libkernel",THREAD_ENTRY(attr_set_inherit)},
        {"JaRMy+QcpeU#libkernel",THREAD_ENTRY(attr_get_detach)}, {"-fA+7ZlGDQs#libkernel",THREAD_ENTRY(attr_get_stack)},
        {"FXPWHNk8Of0#libkernel",THREAD_ENTRY(attr_get_param)}, {"El+cQ20DynU#libkernel",THREAD_ENTRY(attr_set_guard)},
        {"6UgtwV+0zb4#libkernel",THREAD_ENTRY(thread_create)}, {"onNY9Byn-W8#libkernel",THREAD_ENTRY(thread_join)},
        {"4qGrR6eoP9Y#libkernel",THREAD_ENTRY(thread_detach)}, {"3kg7rT0NQIs#libkernel",THREAD_ENTRY(thread_exit)},
        {"T72hz6ffq08#libkernel",THREAD_ENTRY(thread_yield)}, {"1tKyG7RlMJo#libkernel",THREAD_ENTRY(thread_get_prio)},
        {"W0Hpm2X0uPE#libkernel",THREAD_ENTRY(thread_set_prio)}, {"bt3CTBKmGyI#libkernel",THREAD_ENTRY(thread_set_affinity)}, {"rcrVFJsQWRY#libkernel",THREAD_ENTRY(thread_get_affinity)},
        {"GBUY7ywdULE#libkernel",THREAD_ENTRY(thread_rename)}, {"3PtV6p3QNX4#libkernel",THREAD_ENTRY(thread_equal)},
        {"wtkt-teR1so#libkernel",THREAD_ENTRY(posix_attr_init)}, {"zHchY8ft5pk#libkernel",THREAD_ENTRY(posix_attr_destroy)},
        {"E+tyo3lp5Lw#libkernel",THREAD_ENTRY(posix_attr_set_detach)}, {"2Q0z6rnBrTE#libkernel",THREAD_ENTRY(posix_attr_set_stack)},
        {"euKRgm0Vn2M#libkernel",THREAD_ENTRY(posix_attr_set_param)}, {"OxhIB8LB-PQ#libkernel",THREAD_ENTRY(posix_create)},
        {"Jmi+9w9u0E4#libkernel",THREAD_ENTRY(posix_create_name)}, {"h9CcP3J0oVM#libkernel",THREAD_ENTRY(posix_join)},
        {"FJrT5LuUBAU#libkernel",THREAD_ENTRY(thread_exit)},
    };
    for (size_t i=0;i<sizeof(table)/sizeof(*table);++i)
        if (!strcmp(name,table[i].nid)) return (uintptr_t)table[i].fn;
    return 0;
}
void runtime_thread_report(void) {
    thread_lock(&lock);
    printf("Runtime: guest threads created=%zu, exited=%zu, joined=%zu\n",created,exited,joined_count);
    thread_unlock(&lock);
}

