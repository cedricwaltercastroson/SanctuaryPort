// SPDX-License-Identifier: GPL-2.0-only
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#if defined(_MSC_VER)
#define TEST_HOST extern "C"
#else
#define TEST_HOST extern "C" __attribute__((ms_abi))
#endif
extern "C" uintptr_t sanc_native_process_resolve(const char *, int);
extern "C" uintptr_t sanc_native_runtime_resolve(const char *, int);
extern "C" uintptr_t sanc_native_memory_resolve(const char *, int);
extern "C" size_t sanc_native_init_count(void);
extern "C" void runtime_set_procparam(void *);
extern "C" void **runtime_application_heap_api(void);
TEST_HOST uintptr_t sanc_test_call_guest3(uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" { uint64_t sanc_test_plain_hits=0; }
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)
static constexpr const char *ids[]={"959qrazPIrg#libkernel","p5EcQeEeJAE#libkernel","bzQExy189ZI#libc"};
static uintptr_t imp(size_t i) { return sanc_native_runtime_resolve(ids[i],0); }
static uintptr_t addr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
static int resolver() {
    for(size_t i=0;i<3;++i) {
        CHECK(imp(i)); CHECK(imp(i)==sanc_native_process_resolve(ids[i],0));
        CHECK(!sanc_native_runtime_resolve(ids[i],1)); CHECK(!sanc_native_memory_resolve(ids[i],0));
        for(size_t j=0;j<i;++j) CHECK(imp(i)!=imp(j));
    }
    const char *memory[]={"8zTFvBIAIN8#libc","Q3VBxCXhUHs#libc","+P6FRGH4LfA#libc","DfivPArhucg#libc","j4ViWNHEgww#libc"};
    for(auto id:memory) { CHECK(sanc_native_runtime_resolve(id,0)==sanc_native_memory_resolve(id,0)); CHECK(sanc_native_runtime_resolve(id,0)); CHECK(!sanc_native_runtime_resolve(id,1)); }
    CHECK(!sanc_native_runtime_resolve(nullptr,0)); CHECK(!sanc_native_runtime_resolve("",0));
    CHECK(!sanc_native_runtime_resolve("959qrazPIrg#libc",0)); CHECK(!sanc_native_runtime_resolve("p5EcQeEeJAE#libkernel-extra",0));
    CHECK(sanc_native_runtime_resolve("vNe1w4diLCs#libkernel",0)); // migrated in v0.7.6.5
    CHECK(!sanc_native_runtime_resolve("vNe1w4diLCs#libc",0));
    return 0;
}
static int process() {
    CHECK(resolver()==0); int x=1,y=2;
    CHECK(sanc_test_call_guest3(imp(0),99,88,77)==0);
    runtime_set_procparam(&x); CHECK(sanc_test_call_guest3(imp(0),0,0,0)==addr(&x));
    runtime_set_procparam(&y); CHECK(sanc_test_call_guest3(imp(0),0,0,0)==addr(&y));
    runtime_set_procparam(nullptr); CHECK(sanc_test_call_guest3(imp(0),0,0,0)==0);
    CHECK(x==1 && y==2); return 0;
}
static int heap() {
    CHECK(resolver()==0); int x=1,y=2; void *api[]={&x,&y}; void *second[]={&y};
    CHECK(runtime_application_heap_api()==nullptr);
    sanc_test_call_guest3(imp(1),addr(api),0,0); CHECK(runtime_application_heap_api()==api);
    sanc_test_call_guest3(imp(1),addr(second),0,0); CHECK(runtime_application_heap_api()==second);
    sanc_test_call_guest3(imp(1),0,0,0); CHECK(runtime_application_heap_api()==nullptr);
    CHECK(api[0]==&x && api[1]==&y && second[0]==&y); return 0;
}
static int init() {
    CHECK(resolver()==0); auto before=sanc_native_init_count();
    for(int i=0;i<32;++i) sanc_test_call_guest3(imp(2),99,88,77);
    CHECK(sanc_native_init_count()-before==32); return 0;
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    if(!std::strcmp(argv[1],"resolver")) return resolver();
    if(!std::strcmp(argv[1],"process")) return process();
    if(!std::strcmp(argv[1],"heap")) return heap();
    if(!std::strcmp(argv[1],"init")) return init();
    return 2;
}
