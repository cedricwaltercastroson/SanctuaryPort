// SPDX-License-Identifier: GPL-2.0-only
#include <array>
#include <atomic>
#include <barrier>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <thread>
#if defined(_MSC_VER)
#define TEST_HOST extern "C"
#else
#define TEST_HOST extern "C" __attribute__((ms_abi))
#endif
extern "C" uintptr_t sanc_native_runtime_resolve(const char *,int);
extern "C" uintptr_t sanc_native_sync_resolve(const char *,int);
extern "C" size_t sanc_native_guards_acquired(void);
extern "C" size_t sanc_native_guards_released(void);
extern "C" void runtime_set_module_tls(uint64_t,const void *,uint64_t,uint64_t);
extern "C" void runtime_set_libc_tls(const void *,uint64_t,uint64_t);
TEST_HOST uintptr_t sanc_test_call_guest3(uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" { uint64_t sanc_test_plain_hits=0; }
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)
static constexpr const char *ids[]={"vNe1w4diLCs#libkernel","3GPpjQdAMTw#libc","9rAeANT2tyE#libc","2emaaluWzUw#libc"};
static constexpr unsigned char image[]={0x18,0x34,0xa9,0xf2};
static uintptr_t addr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
static uintptr_t call(size_t i, const void *p) { return sanc_test_call_guest3(sanc_native_runtime_resolve(ids[i],0),addr(p),0,0); }
static unsigned char *tls(uint64_t module,uint64_t offset) {
    uint64_t index[]={module,offset}; return reinterpret_cast<unsigned char *>(call(0,index));
}
static int acquire(uint64_t *guard) { return static_cast<int>(call(1,guard)); }
static void release(uint64_t *guard) { (void)call(2,guard); }
static void abort_guard(uint64_t *guard) { (void)call(3,guard); }
static void setup() { runtime_set_libc_tls(image,sizeof image,16); runtime_set_module_tls(7,image,sizeof image,32); }
static int resolver() {
    for(size_t i=0;i<4;++i) {
        auto f=sanc_native_sync_resolve(ids[i],0); CHECK(f); CHECK(f==sanc_native_runtime_resolve(ids[i],0));
        CHECK(!sanc_native_sync_resolve(ids[i],1)); CHECK(!sanc_native_runtime_resolve(ids[i],1));
        for(size_t j=0;j<i;++j) CHECK(f!=sanc_native_sync_resolve(ids[j],0));
    }
    CHECK(!sanc_native_sync_resolve(nullptr,0)); CHECK(!sanc_native_sync_resolve("",0));
    CHECK(!sanc_native_sync_resolve("3GPpjQdAMTw#libkernel",0));
    CHECK(!sanc_native_runtime_resolve("vNe1w4diLCs#libkernel-extra",0)); return 0;
}
static int tls_layout() {
    setup(); auto a=tls(2,0), b=tls(7,0); CHECK(a && b && a!=b);
    CHECK(!std::memcmp(a,image,sizeof image) && !std::memcmp(b,image,sizeof image));
    for(size_t i=sizeof image;i<16;++i) CHECK(a[i]==0);
    for(size_t i=sizeof image;i<32;++i) CHECK(b[i]==0);
    CHECK(tls(2,15)==a+15 && tls(7,31)==b+31);
    a[0]=0x55; b[0]=0x66; CHECK(*tls(2,0)==0x55 && *tls(7,0)==0x66); CHECK(image[0]==0x18); return 0;
}
static int tls_threads() {
    setup(); auto main=tls(2,0); main[0]=0xee;
    constexpr size_t n=8; std::array<std::thread,n> workers; std::array<unsigned char*,n> addresses{};
    std::array<int,n> failed{}; std::barrier gate(static_cast<std::ptrdiff_t>(n));
    for(size_t i=0;i<n;++i) workers[i]=std::thread([&,i]{
        auto ptr=tls(2,0), other=tls(7,0); addresses[i]=ptr;
        if(ptr[0]!=image[0] || ptr[15]!=0 || other[0]!=image[0]) ++failed[i];
        ptr[0]=static_cast<unsigned char>(i+1); other[31]=static_cast<unsigned char>(i+21);
        gate.arrive_and_wait();
        for(int j=0;j<1000;++j) if(tls(2,0)!=ptr || *tls(2,0)!=i+1 || *tls(7,31)!=i+21) ++failed[i];
    });
    for(auto &w:workers) w.join();
    for(size_t i=0;i<n;++i) { CHECK(!failed[i]); CHECK(addresses[i]!=main); for(size_t j=0;j<i;++j) CHECK(addresses[i]!=addresses[j]); }
    CHECK(main[0]==0xee); return 0;
}
static int guards() {
    alignas(8) uint64_t a=0,b=0,finished=1; auto ac=sanc_native_guards_acquired(), re=sanc_native_guards_released();
    CHECK(acquire(&finished)==0); CHECK(acquire(&a)==1); CHECK((a>>32)!=0 && (a&UINT64_C(0xffffffff))==0);
    CHECK(acquire(&b)==1 && a==b); abort_guard(&a); CHECK(a==0); CHECK(acquire(&a)==1);
    release(&a); release(&b); CHECK(a==1 && b==1); CHECK(acquire(&a)==0);
    CHECK(sanc_native_guards_acquired()-ac==3 && sanc_native_guards_released()-re==2);
    // Abort clears only the owner word, preserving all low bits as upstream does.
    uint64_t layout=UINT64_C(0x1234567800000040); abort_guard(&layout); CHECK(layout==0x40); return 0;
}
static int contention() {
    constexpr size_t n=8, rounds=128; alignas(8) std::array<uint64_t,rounds> guards{};
    std::array<unsigned,rounds> payload{}; std::array<std::thread,n> workers; std::array<unsigned,n> failures{};
    std::barrier gate(static_cast<std::ptrdiff_t>(n));
    auto ac=sanc_native_guards_acquired(),re=sanc_native_guards_released();
    for(size_t i=0;i<n;++i) workers[i]=std::thread([&,i]{
        for(size_t j=0;j<rounds;++j) {
            gate.arrive_and_wait();
            if(acquire(&guards[j])) { std::this_thread::yield(); payload[j]=static_cast<unsigned>(j+100); release(&guards[j]); }
            if(payload[j]!=j+100) ++failures[i];
        }
    });
    for(auto &w:workers) w.join();
    for(auto f:failures) CHECK(f==0); for(auto g:guards) CHECK(g==1);
    CHECK(sanc_native_guards_acquired()-ac==rounds && sanc_native_guards_released()-re==rounds);
    // Abort in one thread, retry from another. The owner tag must not follow the host thread.
    alignas(8) uint64_t retry=0; std::atomic<bool> entered{false}; int result=0;
    CHECK(acquire(&retry)==1);
    std::thread waiter([&]{ entered.store(true); result=acquire(&retry); if(result==1) release(&retry); });
    while(!entered.load()) std::this_thread::yield(); abort_guard(&retry); waiter.join();
    CHECK(result==1 && retry==1); return 0;
}
int main(int argc,char **argv) {
    if(argc!=2) return 2; const char *mode=argv[1];
    if(!std::strcmp(mode,"resolver")) return resolver();
    if(!std::strcmp(mode,"tls-layout")) return tls_layout();
    if(!std::strcmp(mode,"tls-threads")) return tls_threads();
    if(!std::strcmp(mode,"guards")) return guards();
    if(!std::strcmp(mode,"contention")) return contention();
    if(!std::strcmp(mode,"bad-module")) { setup(); (void)tls(1,0); return 3; }
    if(!std::strcmp(mode,"bad-offset")) { setup(); (void)tls(2,16); return 3; }
    if(!std::strcmp(mode,"bad-size")) { runtime_set_module_tls(2,image,4,3); return 3; }
    if(!std::strcmp(mode,"recursive")) { alignas(8) uint64_t g=0; (void)acquire(&g); (void)acquire(&g); return 3; }
    return 2;
}
