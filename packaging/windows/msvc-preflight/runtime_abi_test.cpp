// SPDX-License-Identifier: GPL-2.0-only
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <thread>
#include <array>
#if defined(_MSC_VER)
#define TEST_HOST extern "C"
#else
#define TEST_HOST extern "C" __attribute__((ms_abi))
#endif
extern "C" uintptr_t sanc_native_memory_resolve(const char *, int);
extern "C" size_t sanc_native_memory_count(void);
extern "C" void sanc_native_finalize_callback(uintptr_t, void *, int);
TEST_HOST uintptr_t sanc_test_call_guest3(uintptr_t, uintptr_t, uintptr_t, uintptr_t);
extern "C" void sanc_test_guest_plain(void);
extern "C" void sanc_test_guest_arg(void);
extern "C" { uint64_t sanc_test_plain_hits=0; }
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); return 1; } } while(0)
static uintptr_t addr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
static constexpr const char *nids[]={"8zTFvBIAIN8#libc","Q3VBxCXhUHs#libc","+P6FRGH4LfA#libc","DfivPArhucg#libc","j4ViWNHEgww#libc"};
static uintptr_t imp(size_t i) { return sanc_native_memory_resolve(nids[i],0); }
static int resolver() {
    for(size_t i=0;i<5;++i) {
        CHECK(imp(i)); CHECK(imp(i)==imp(i)); CHECK(!sanc_native_memory_resolve(nids[i],1));
        for(size_t j=0;j<i;++j) CHECK(imp(i)!=imp(j));
    }
    CHECK(!sanc_native_memory_resolve(nullptr,0));
    CHECK(!sanc_native_memory_resolve("",0));
    CHECK(!sanc_native_memory_resolve("j4ViWNHEgww#libkernel",0));
    CHECK(!sanc_native_memory_resolve("j4ViWNHEgww#libc-extra",0));
    return 0;
}
static int memory() {
    CHECK(resolver()==0);
    char b[32]; std::memset(b,0x5a,sizeof b); const char s[]="Sanctuary";
    const auto start=sanc_native_memory_count();
    CHECK(sanc_test_call_guest3(imp(0),addr(b+1),0x141,7)==addr(b+1));
    CHECK(b[0]=='Z' && b[8]=='Z' && std::memcmp(b+1,"AAAAAAA",7)==0);
    CHECK(sanc_test_call_guest3(imp(1),addr(b),addr(s),sizeof s)==addr(b));
    CHECK(std::strcmp(b,s)==0 && b[sizeof s]=='Z');
    CHECK(sanc_test_call_guest3(imp(2),addr(b+2),addr(b),sizeof s)==addr(b+2));
    CHECK(std::strcmp(b+2,s)==0);
    CHECK(sanc_test_call_guest3(imp(2),addr(b),addr(b+2),sizeof s)==addr(b));
    CHECK(std::strcmp(b,s)==0);
    CHECK(static_cast<int32_t>(sanc_test_call_guest3(imp(3),addr(b),addr(s),sizeof s))==0);
    CHECK(static_cast<int32_t>(sanc_test_call_guest3(imp(3),addr("a"),addr("z"),1))<0);
    CHECK(static_cast<int32_t>(sanc_test_call_guest3(imp(3),addr("z"),addr("a"),1))>0);
    CHECK(sanc_test_call_guest3(imp(0),addr(b),0,0)==addr(b));
    CHECK(std::strcmp(b,s)==0);
    CHECK(sanc_test_call_guest3(imp(4),addr(b),0,0)==sizeof s-1);
    CHECK(sanc_test_call_guest3(imp(4),addr(""),0,0)==0);
    CHECK(sanc_native_memory_count()-start==8);
    return 0;
}
static int callbacks() {
    uint64_t marker=0;
    sanc_native_finalize_callback(0,&marker,1); CHECK(marker==0);
    for(int i=0;i<50;++i) {
        sanc_native_finalize_callback(reinterpret_cast<uintptr_t>(&sanc_test_guest_plain),nullptr,0);
        sanc_native_finalize_callback(reinterpret_cast<uintptr_t>(&sanc_test_guest_arg),&marker,1);
        CHECK(marker==UINT64_C(0xfedcba9876543210)); marker=0;
    }
    CHECK(sanc_test_plain_hits==50);
    return 0;
}
static int threads() {
    CHECK(resolver()==0);
    const auto start=sanc_native_memory_count();
    std::array<int,4> failures{}; std::array<std::thread,4> workers;
    for(size_t i=0;i<workers.size();++i) workers[i]=std::thread([i,&failures] {
        char buf[16];
        for(int j=0;j<1000;++j) {
            if(sanc_test_call_guest3(imp(0),addr(buf),i+65,sizeof buf)!=addr(buf)) ++failures[i];
            for(char c:buf) if(c!=static_cast<char>(i+65)) ++failures[i];
        }
    });
    for(auto &t:workers) t.join();
    for(auto n:failures) CHECK(n==0);
    CHECK(sanc_native_memory_count()-start==4000);
    return 0;
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    if(!std::strcmp(argv[1],"resolver")) return resolver();
    if(!std::strcmp(argv[1],"memory")) return memory();
    if(!std::strcmp(argv[1],"callbacks")) return callbacks();
    if(!std::strcmp(argv[1],"threads")) return threads();
    return 2;
}
