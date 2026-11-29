// SPDX-License-Identifier: GPL-2.0-only
#define _GNU_SOURCE
#include "abi/native_guest_call.h"
#include "isa_rewrite.h"
#include "runtime.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#endif
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); exit(1); } } while (0)
SANC_MODULE_DEF int sanc_test_call3_preserved(void);
SANC_MODULE_DEF uint64_t sanc_test_call7(uintptr_t entry,const uint64_t args[7]);
void sanc_test_guest_seven(void);
void sanc_test_isa_sse(void);
void sanc_test_isa_avx(void);
void sanc_guest_vmem_direct_map_named(void);
void sanc_test_guest_trap(void);
void sanc_test_trap_return(void);
static unsigned finalizers;
/* Only the trap diagnostics are substituted here: the production bridge must pass
 * the original guest return address. This fixture never links the real probe main. */
SANC_MODULE_DEF void sanc_host_loader_exit(void) { ++finalizers; }
SANC_MODULE_DEF void sanc_host_loader_unresolved(uint32_t id,uintptr_t arg,uintptr_t caller) {
    CHECK(id==31 && arg==UINT64_C(0x1122334455667788) && caller==(uintptr_t)sanc_test_trap_return);
    puts("PASS: trap"); exit(0);
}
/* Fixture's only substituted runtime service. Production errno belongs to the guest TLS module. */
#ifdef _WIN32
static __declspec(thread) int32_t fixture_errno;
#else
static _Thread_local int32_t fixture_errno;
#endif
int32_t *runtime_errno(void) { return &fixture_errno; }
SANC_MODULE_DEF uint64_t sanc_test_host_seven(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g) {
    return a + 10*b + 100*c + 1000*d + 10000*e + 100000*f + 1000000*g;
}
static uint64_t call(uintptr_t entry,uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g) {
    CHECK(entry); const uint64_t args[]={a,b,c,d,e,f,g}; return sanc_test_call7(entry,args);
}
static void abi(void) {
    CHECK(sanc_test_call3_preserved());
    CHECK(call((uintptr_t)sanc_test_guest_seven,1,2,3,4,5,6,7)==7654321);
    (void)sanc_guest_call3((uintptr_t)sanc_guest_loader_exit,0,0,0);
    CHECK(finalizers==1);
}
static void vector_test(int avx) {
    if (avx && !sanc_isa_avx_enabled()) { puts("SKIP: host OS does not enable AVX state"); return; }
    IsaSite site={0}; IsaRegs regs={0};
    site.kind=ISA_BLSR; site.width=64; site.dst=0; site.src1=1; site.src2=ISA_NO_REG;
    regs.gpr[1]=0xf0;
    CHECK(sanc_guest_call3((uintptr_t)(avx?sanc_test_isa_avx:sanc_test_isa_sse),
          (uintptr_t)(avx?sanc_isa_guest_avx:sanc_isa_guest_sse),(uintptr_t)&site,(uintptr_t)&regs)==1);
    CHECK(regs.gpr[0]==0xe0 && regs.gpr[1]==0xf0);
}
static void generated(void) {
    /* Original guest: mov ecx,edi; blsr ecx,ecx; mov eax,ecx; ret. The BLSR is always rewritten. */
    static const unsigned char code[]={0x89,0xf9,0xc4,0xe2,0x70,0xf3,0xc9,0x89,0xc8,0xc3};
    enum { PAGE=4096 }; unsigned char *mem;
#ifdef _WIN32
    mem=VirtualAlloc(NULL,2*PAGE,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); CHECK(mem);
#else
    mem=mmap(NULL,2*PAGE,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0); CHECK(mem!=MAP_FAILED);
#endif
    memcpy(mem,code,sizeof code); IsaSite site={0}; uint64_t hits=0; IsaTable table={0};
    site.offset=2; site.kind=ISA_BLSR; site.mode=ISA_MODE_JMP; site.length=5; site.width=32;
    site.dst=1; site.src1=1; site.src2=site.base=site.index=ISA_NO_REG;
    memcpy(site.original,code+2,5); table.sites=&site; table.hits=&hits; table.count=1; table.image_size=PAGE;
    IsaReport report=isa_rewrite_apply(&table,mem,mem+PAGE,CPU_SET_BMI1);
    CHECK(report.rewritten==1 && report.jmp==1);
#ifdef _WIN32
    DWORD old; CHECK(VirtualProtect(mem,2*PAGE,PAGE_EXECUTE_READ,&old)); CHECK(FlushInstructionCache(GetCurrentProcess(),mem,2*PAGE));
#else
    CHECK(!mprotect(mem,2*PAGE,PROT_READ|PROT_EXEC));
#endif
    CHECK(sanc_guest_call3((uintptr_t)mem,0xf0,0,0)==0xe0);
    CHECK(sanc_guest_call3((uintptr_t)mem,1,0,0)==0 && hits==2);
#ifdef _WIN32
    CHECK(VirtualFree(mem,0,MEM_RELEASE));
#else
    CHECK(!munmap(mem,2*PAGE));
#endif
}
static void memory(void) {
    enum { PAGE=65536 }; int64_t physical=-1; void *x=NULL,*y=NULL;
    uintptr_t alloc=runtime_memory_resolve("rTXw65xmLIA#libkernel"),map=runtime_memory_resolve("L-Q3LEjIbgA#libkernel");
    uintptr_t unmap=runtime_memory_resolve("cQke9UuBQOk#libkernel"),release=runtime_memory_resolve("MBuItvba6z8#libkernel");
    CHECK(!runtime_memory_resolve("unknown#libkernel"));
    CHECK(call(runtime_memory_resolve("pO96TwzOm5E#libkernel"),0,0,0,0,0,0,0)>=UINT64_C(5056)*1024*1024);
    runtime_memory_reserve();
    CHECK(call(alloc,0,16*PAGE,PAGE,PAGE,0,(uintptr_t)&physical,0)==0 && physical==0);
    CHECK(call(map,(uintptr_t)&x,PAGE,3,0,physical,PAGE,0)==0 && x);
    CHECK(call((uintptr_t)sanc_guest_vmem_direct_map_named,(uintptr_t)&y,PAGE,3,0,physical,PAGE,(uintptr_t)"alias")==0 && y && x!=y);
    CHECK(runtime_memory_is_mapped((uintptr_t)x,PAGE));
    CHECK(*(uint64_t*)x==0); *(uint64_t*)x=UINT64_C(0xabcdef0123456789); CHECK(*(uint64_t*)y==*(uint64_t*)x);
    void *lo=NULL,*hi=NULL; uint32_t prot=0;
    CHECK(call(runtime_memory_resolve("WFcfL2lzido#libkernel"),(uintptr_t)x,(uintptr_t)&lo,(uintptr_t)&hi,(uintptr_t)&prot,0,0,0)==0);
    CHECK((uintptr_t)lo<=(uintptr_t)x && (uintptr_t)hi>=(uintptr_t)x+PAGE && prot==3);
    CHECK(call(unmap,(uintptr_t)x,PAGE,0,0,0,0,0)==0 && !runtime_memory_is_mapped((uintptr_t)x,PAGE));
    CHECK(call(unmap,(uintptr_t)y,PAGE,0,0,0,0,0)==0);
    CHECK(call(release,physical,PAGE,0,0,0,0,0)==0);
    CHECK(call(alloc,0,16*PAGE,PAGE,PAGE,0,(uintptr_t)&physical,0)==0 && physical==0);
    x=NULL; CHECK(call(map,(uintptr_t)&x,PAGE,3,0,physical,PAGE,0)==0 && *(uint64_t*)x==0);
    CHECK(call(release,physical,PAGE,0,0,0,0,0)==0);
}
int main(int argc,char **argv) {
    CHECK(argc==2);
    if (!strcmp(argv[1],"abi")) abi();
    else if (!strcmp(argv[1],"sse")) vector_test(0);
    else if (!strcmp(argv[1],"avx")) vector_test(1);
    else if (!strcmp(argv[1],"rewrite")) generated();
    else if (!strcmp(argv[1],"vmem")) memory();
    else if (!strcmp(argv[1],"trap")) {
        (void)sanc_guest_call3((uintptr_t)sanc_test_guest_trap,31,UINT64_C(0x1122334455667788),(uintptr_t)sanc_guest_loader_unresolved);
        CHECK(0); /* the unsupported-import trap must terminate the process */
    }
    else return 2;
    printf("PASS: %s\n",argv[1]); return 0;
}
