/* SPDX-License-Identifier: GPL-2.0-only */
#include "runtime.h"
#include "abi/native_module.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifdef _WIN32
uint32_t runtime_thread_tcb_offset(void);
#else
#include <sys/mman.h>
/* Portable harness only: upstream allocator may fall back to pthread stacks. */
void *runtime_low_map(size_t size,int prot) { (void)size; (void)prot; return NULL; }
#endif
void runtime_report(void) {} /* test executable only; no production stub */
uint64_t runtime_process_time_counter(void);
#ifdef SANC_TEST_LEGACY
#include "abi/import_symbols.h"
uintptr_t runtime_lookup(const RuntimeExport *table,size_t count,const char *nid) {
    const char *symbol=sanc_import_symbol(nid);
    if (!symbol) return 0;
    for (size_t i=0;i<count;i++) if (!strcmp(symbol,table[i].name)) return (uintptr_t)table[i].function;
    return 0;
}
#endif
#define CHECK(c) do { if (!(c)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#c); exit(1); } } while (0)
SANC_MODULE_DEF uint64_t sanc_test_call_guest6(uintptr_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
void sanc_test_thread_once(void);
void sanc_test_thread_destructor(void);
void sanc_test_thread_worker(void);
int sanc_thread_once_count;
static uint64_t call(uintptr_t p,uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f) {
    CHECK(p); return sanc_test_call_guest6(p,a,b,c,d,e,f);
}
#define P(v) ((uint64_t)(uintptr_t)(v))
#define K(n) runtime_kernel_resolve(n "#libkernel")
#define T(n) runtime_thread_resolve(n "#libkernel")
#define C0(p) call(p,0,0,0,0,0,0)
#define C1(p,a) call(p,P(a),0,0,0,0,0)
#define C2(p,a,b) call(p,P(a),P(b),0,0,0,0)
#define C5(p,a,b,c,d,e) call(p,P(a),P(b),P(c),P(d),P(e),0)
typedef struct {
    uintptr_t self,error,once,set,exit;
    int *once_state; void (*once_func)(void);
    uint64_t key; int *destructor_counter;
    uint32_t tcb_offset, early_exit;
    uint64_t observed_self,observed_errno,observed_tls;
} Worker;
_Static_assert(offsetof(Worker,observed_self)==80,"guest fixture layout");
static void threads(void) {
    uint64_t tls[2]={UINT64_C(0x123456789abcdef0),0};
    runtime_set_main_tls(tls,sizeof(tls),sizeof(tls),16);
    runtime_thread_attach_main();
    uint64_t main_self=C0(T("aI+OeCz8xrQ"));
    int32_t *main_errno=(int32_t *)(uintptr_t)C0(T("9BcDykPmo1I"));
    *main_errno=7;
    int once=0,destructors=0; uint32_t key=0;
    CHECK(C2(K("geDaqgH9lTg"),&key,sanc_test_thread_destructor)==0);
    Worker w[2]={0}; void *handles[2]={0};
    for (int i=0;i<2;i++) {
        w[i].self=T("aI+OeCz8xrQ"); w[i].error=T("9BcDykPmo1I");
        w[i].once=K("14bOACANTBo"); w[i].set=K("+BzXYkqYeLE"); w[i].exit=T("3kg7rT0NQIs");
        w[i].once_state=&once; w[i].once_func=sanc_test_thread_once; w[i].key=key; w[i].destructor_counter=&destructors;
#ifdef _WIN32
        w[i].tcb_offset=runtime_thread_tcb_offset();
#endif
        w[i].early_exit=(uint32_t)i;
        CHECK(C5(T("6UgtwV+0zb4"),&handles[i],0,sanc_test_thread_worker,&w[i],"native-test")==0);
    }
    for (int i=0;i<2;i++) {
        void *value=NULL;
        CHECK(C2(T("onNY9Byn-W8"),handles[i],&value)==0);
        CHECK(value==&w[i] && w[i].observed_self==P(handles[i]) && w[i].observed_self!=main_self);
        CHECK(w[i].observed_errno!=P(main_errno) && w[i].observed_tls==tls[0]);
        CHECK((uint32_t)C2(T("onNY9Byn-W8"),handles[i],0)==UINT32_C(0x80020016));
    }
    CHECK(w[0].observed_errno!=w[1].observed_errno || w[0].observed_self!=w[1].observed_self);
    CHECK(*main_errno==7 && once==1 && sanc_thread_once_count==1 && destructors==2);
    CHECK(C1(K("PrdHuuDekhY"),key)==0);
}
static void clocks(void) {
    int64_t t[2]={0},wall[2]={0};
    CHECK(C2(K("QBi7HCK03hw"),0,t)==0 && t[0]>1700000000 && t[1]>=0 && t[1]<1000000000);
    CHECK(C1(K("ejekcaNQNq0"),wall)==0 && wall[0]>=t[0] && wall[0]-t[0]<5 && wall[1]>=0 && wall[1]<1000000);
    CHECK((uint32_t)C2(K("QBi7HCK03hw"),999,t)==UINT32_C(0x80020016));
    uint64_t first=runtime_process_time_counter();
    CHECK(runtime_process_time_counter()>=first);
    uint64_t hz=C0(K("1j3S3n-tTW4")); CHECK(hz>1000000);
    CHECK(C0(K("1j3S3n-tTW4"))==hz);
    int32_t mib[2]={6,7},page=0; uint64_t size=sizeof(page);
    CHECK(call(K("DFmMT80xcNI"),P(mib),2,P(&page),P(&size),0,0)==0 && page==16384 && size==4);
    CHECK(!runtime_kernel_resolve("QBi7HCK03hw#libc") && !runtime_thread_resolve("bogus#libkernel"));
}
int main(int argc,char **argv) {
    CHECK(argc==2);
    if (!strcmp(argv[1],"threads")) threads();
    else if (!strcmp(argv[1],"clocks")) clocks();
    else return 2;
    puts("PASS"); return 0;
}
