// SPDX-License-Identifier: GPL-2.0-only
#include "abi/native_content.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <chrono>
#if defined(_MSC_VER)
extern "C" uintptr_t sanc_test_call_guest5(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
#else
// Linux harness invokes the same generated guest-side symbols with SysV.
// The native Windows build uses the MASM caller above, not this fallback.
static uintptr_t sanc_test_call_guest5(uintptr_t entry,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e) {
    using Entry=uintptr_t (__attribute__((sysv_abi)) *)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
    return reinterpret_cast<Entry>(entry)(a,b,c,d,e);
}
#endif
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); return 1; } } while (0)
static uintptr_t p(const void *a) { return reinterpret_cast<uintptr_t>(a); }
static uint32_t call(const char *id,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0) {
    const auto entry=runtime_content_resolve(id);
    if (!entry) { std::fprintf(stderr,"Missing %s\n",id); std::exit(2); }
    return static_cast<uint32_t>(sanc_test_call_guest5(entry,a,b,c,d,e));
}
static constexpr auto load="g8cM39EUZ6o#libSceSysmodule";
static constexpr auto internal="hHrGoGoNf+s#libSceSysmodule";
static constexpr auto loaded="fMP5NHUOaMk#libSceSysmodule";
static constexpr auto unload="eR2bZFAAU0Q#libSceSysmodule";
static constexpr auto init="R9lA82OraNs#libSceAppContent";
static constexpr auto param="99b82IKXpH4#libSceAppContent";
static constexpr auto list="xnd8BJzAxmk#libSceAppContent";
static constexpr auto mount="VANhIWcqYak#libSceAppContent";
static constexpr auto unmount="3rHWaV-1KC4#libSceAppContent";
static const uint32_t profile[]={1,13,0x80000000,0,7};
static int resolver() {
    const char *ids[]={load,internal,loaded,unload,init,param,list,mount,unmount};
    for (auto id:ids) CHECK(runtime_content_resolve(id));
    CHECK(!runtime_content_resolve(nullptr));
    CHECK(!runtime_content_resolve("g8cM39EUZ6o#libkernel"));
    return 0;
}
static int lifecycle() {
    runtime_content_configure(profile);
    CHECK(call(loaded,0)==0x805a1000u);
    CHECK(call(loaded,0xb4)==0x805a1001u);
    struct { int32_t result; uint32_t canary; } fifth={-1,0x1234abcd};
    CHECK(call(internal,0xd7,42,0x12345678,UINT64_C(0xdeadbeefcafef00d),p(&fifth.result))==0);
    CHECK(fifth.result==0 && fifth.canary==0x1234abcd);
    CHECK(call(loaded,0xd7)==0 && call(unload,0xd7)==0);
    fifth.result=17;
    CHECK(call(internal,0,42,0x12345678,0,p(&fifth.result))==0x805a1000u && fifth.result==17);
    CHECK(call(load,0xb4)==0 && call(load,0xb4)==0);
    unsigned char initial[32]={};
    struct { unsigned char boot[40]; uint32_t canary; } b;
    std::memset(&b,0xa5,sizeof(b));
    initial[31]=1; CHECK(call(init,p(initial),p(b.boot))==0x80d90002u); initial[31]=0;
    CHECK(b.boot[0]==0xa5 && call(init,p(initial),p(b.boot))==0);
    for (auto x:b.boot) CHECK(x==0);
    CHECK(b.canary==0xa5a5a5a5u);
    CHECK(call(init,p(initial),p(b.boot))==0x80d90003u);
    for (unsigned i=0;i<5;++i) {
        struct { int32_t value; uint32_t canary; } result={-1,0xabcdef};
        CHECK(call(param,i,p(&result.value))==0 && static_cast<uint32_t>(result.value)==profile[i]);
        CHECK(result.canary==0xabcdefu);
    }
    int32_t value=77; CHECK(call(param,5,p(&value))==0x80d90002u && value==77);
    CHECK(call(unload,0xb4)==0 && call(loaded,0xb4)==0);
    CHECK(call(unload,0xb4)==0 && call(loaded,0xb4)==0x805a1001u);
    CHECK(call(load,0xb4)==0 && call(init,p(initial),p(b.boot))==0 && call(unload,0xb4)==0);
    return 0;
}
static int addons() {
    namespace fs=std::filesystem;
    auto root=fs::temp_directory_path()/ ("sanc-content-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 2;
    struct Cleanup { fs::path root; ~Cleanup() { std::error_code ec; fs::remove_all(root,ec); } } cleanup{root};
    auto a=root/"first", b=root/"second";
    fs::create_directories(a/"0123456789ABCDEF"); fs::create_directories(b/"0123456789ABCDEF");
    fs::create_directories(b/"FEDCBA9876543210"); fs::create_directories(b/"bad");
#if defined(_WIN32)
    auto dirs=a.u8string()+u8";"+b.u8string();
    CHECK(_putenv_s("SANCTUARY_ADDCONT_DIR",reinterpret_cast<const char *>(dirs.c_str()))==0);
#else
    auto dirs=a.string()+":"+b.string(); CHECK(setenv("SANCTUARY_ADDCONT_DIR",dirs.c_str(),1)==0);
#endif
    runtime_content_configure(profile); CHECK(call(load,0xb4)==0);
    unsigned char in[32]={}, out[40]={}; CHECK(call(init,p(in),p(out))==0);
    struct { uint32_t hits, canary; } h={99,0x12345678};
    CHECK(call(list,0,0,0,p(&h.hits))==0 && h.hits==2 && h.canary==0x12345678u);
    struct Entry { char name[17]; unsigned char pad[3]; uint32_t status; };
    static_assert(sizeof(Entry)==24);
    struct { Entry entries[2]; uint32_t canary; } entries={}; entries.canary=0xabcdef12;
    CHECK(call(list,0,p(entries.entries),2,p(&h.hits))==0 && h.hits==2 && entries.canary==0xabcdef12u);
    bool first=false,second=false;
    for (auto &e:entries.entries) { CHECK(e.status==4 && e.name[16]==0); first|=!std::strcmp(e.name,"0123456789ABCDEF"); second|=!std::strcmp(e.name,"FEDCBA9876543210"); }
    CHECK(first && second && runtime_content_addons_ready()==2);
    CHECK(call(list,1,0,0,p(&h.hits))==0 && h.hits==0);
    CHECK(call(mount,0,0,0)==0x80d90007u && call(unmount,0)==0);
    CHECK(call(unload,0xb4)==0 && runtime_content_addons_ready()==0);
    return 0;
}
int main(int argc,char **argv) {
    if (argc!=2) return 2;
    if (!std::strcmp(argv[1],"resolver")) return resolver();
    if (!std::strcmp(argv[1],"lifecycle")) return lifecycle();
    if (!std::strcmp(argv[1],"addons")) return addons();
    return 2;
}
