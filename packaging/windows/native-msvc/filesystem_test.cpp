// SPDX-License-Identifier: GPL-2.0-only
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <string>
#include <system_error>
namespace fs=std::filesystem;
extern "C" uintptr_t runtime_file_resolve(const char *);
extern "C" uintptr_t runtime_savedata_resolve(const char *);
extern "C" void runtime_file_configure(const char *,const char *);
extern "C" void runtime_savedata_configure(const char *);
// Test-only dependency implementations. Production kernel/profile modules
// still need to be integrated; none of these stubs is in the native library.
static int32_t guest_errno;
extern "C" int32_t *runtime_errno() { return &guest_errno; }
extern "C" int32_t runtime_guest_errno(int e) {
    if(e==EROFS) return 30;
    if(e==ENOENT) return 2;
    if(e==EBADF) return 9;
    if(e==EACCES) return 13;
    return e;
}
extern "C" void runtime_profile_dir(int user,char *out) { std::snprintf(out,16,"%d",user); }
#ifdef _MSC_VER
extern "C" uintptr_t sanc_test_call_guest6(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
#else
static uintptr_t sanc_test_call_guest6(uintptr_t e,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t f,uintptr_t g) {
    using Entry=uintptr_t (__attribute__((sysv_abi)) *)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
    return reinterpret_cast<Entry>(e)(a,b,c,d,f,g);
}
#endif
#define CHECK(x) do { if(!(x)) { std::fprintf(stderr,"FAIL %s:%d %s\n",__FILE__,__LINE__,#x); std::abort(); } } while(0)
static uintptr_t p(const void *a) { return reinterpret_cast<uintptr_t>(a); }
using Resolver=uintptr_t (*)(const char *);
static uintptr_t call(Resolver r,const char *nid,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0) {
    auto entry=r(nid); CHECK(entry); return sanc_test_call_guest6(entry,a,b,c,d,e,0);
}
#define F(...) call(runtime_file_resolve,__VA_ARGS__)
#define S(...) static_cast<uint32_t>(call(runtime_savedata_resolve,__VA_ARGS__))
static constexpr auto op="1G3lF1Gg1k8#libkernel",rd="Cg4srZ6TKbU#libkernel",wr="4wSze92BhLI#libkernel",cl="UK2Tl2DWUns#libkernel",pr="+r3rMFwItV4#libkernel",seek="oib76F-12fk#libkernel",ents="taRWhTJFTgE#libkernel";
static constexpr auto init="ZkZhskCPXFw#libSceSaveData",term="yKDy8S5yLA0#libSceSaveData",mount2="0z45PIH+SNI#libSceSaveData",umount="BMR4F-Uek3E#libSceSaveData",setparam="85zul--eGXs#libSceSaveData",getparam="XgvSuIdnMlw#libSceSaveData",setup="v7AAAMo0Lz4#libSceSaveData",getmem="7Bt5pBC-Aco#libSceSaveData",setmem="h3YURzXGSVQ#libSceSaveData";
static std::string path(const fs::path &a) { auto u=a.generic_u8string(); return std::string(u.begin(),u.end()); }
static void set_lower(const std::string &a) {
#ifdef _WIN32
    CHECK(_putenv_s("SANCTUARY_APP0_LOWER",a.c_str())==0);
#else
    CHECK(setenv("SANCTUARY_APP0_LOWER",a.c_str(),1)==0);
#endif
}
static void put(const fs::path &a,const char *s) { std::ofstream f(a,std::ios::binary); f<<s; CHECK(f.good()); }
static void expect(const char *guest,const char *data) {
    auto fd=F(op,p(guest)); CHECK(fd>=3 && fd<1024); char b[64]={};
    CHECK(F(rd,fd,p(b),sizeof(b))==std::strlen(data)); CHECK(!std::strcmp(b,data)); CHECK(!F(cl,fd));
}
static void files() {
    CHECK(!runtime_file_resolve(nullptr)); CHECK(!runtime_file_resolve("1G3lF1Gg1k8#libc"));
    expect("/app0/base","base"); expect("/app0/both","new");
    CHECK(static_cast<uint32_t>(F(op,p("/app0/base"),2))==0x8002001eu);
    CHECK(static_cast<uint32_t>(F(op,p("/app0/../base")))==0x8002000du);
    auto fd=F(op,p("/data/io"),0x602,0644); CHECK(fd>=3 && fd<1024);
    CHECK(F(wr,fd,p("abcdef"),6)==6); CHECK(F(seek,fd,1,0)==1);
    char b[8]={}; CHECK(F(pr,fd,p(b),2,3)==2 && !std::strcmp(b,"de"));
    CHECK(F(seek,fd,0,1)==1); CHECK(!F(cl,fd));
    fd=F(op,p("/app0"),0x20000); CHECK(fd>=3 && fd<1024);
    char list[4096]={}; int64_t base=-1; auto n=F(ents,fd,p(list),sizeof(list),p(&base));
    CHECK(n>0 && n<=sizeof(list) && base==0); int a=0,c=0;
    for(size_t i=0;i<n;) { uint16_t len; std::memcpy(&len,list+i+4,2); CHECK(len>=8 && len<=n-i);
        if(!std::strcmp(list+i+8,"base")) ++a; if(!std::strcmp(list+i+8,"both")) ++c; i+=len; }
    CHECK(a==1 && c==1); CHECK(!F(cl,fd));
}
struct DirName { char name[32]; };
struct Mount2 { int32_t user,pad; const DirName *dir; uint64_t blocks; uint32_t mode; uint8_t reserved[32]; int32_t pad2; };
struct MountResult { char point[16]; uint64_t required; uint32_t unused,status; uint8_t reserved[28]; int32_t pad; };
struct SearchCond { int32_t user,pad; const void *title; const DirName *dir; uint32_t key,order; uint8_t reserved[32]; };
struct SearchResult { uint32_t hits; int32_t pad; DirName *names; uint32_t capacity,count; void *params,*infos; uint8_t reserved[12]; int32_t pad2; };
static_assert(sizeof(Mount2)==64 && sizeof(MountResult)==64 && sizeof(SearchCond)==64 && sizeof(SearchResult)==56);
static void saves(const fs::path &user) {
    CHECK(!runtime_savedata_resolve(nullptr)); CHECK(!runtime_savedata_resolve("ZkZhskCPXFw#libkernel")); CHECK(!S(init));
    DirName name={"TEST_SLOT"}; Mount2 m={1,0,&name,32768,32}; MountResult r={};
    CHECK(!S(mount2,p(&m),p(&r)) && r.status==1); auto guest=std::string(r.point)+"/hero.dat";
    auto fd=F(op,p(guest.c_str()),0x602,0644); CHECK(fd>=3 && fd<1024); CHECK(F(wr,fd,p("hero"),4)==4); CHECK(!F(cl,fd));
    CHECK(!S(setparam,p(r.point),1,p("Hero"),4)); char title[128]={}; uint64_t got=0;
    CHECK(!S(getparam,p(r.point),1,p(title),sizeof(title),p(&got)) && got==5 && !std::strcmp(title,"Hero"));
    CHECK(!S(umount,p(r.point))); CHECK(fs::file_size(user/"savedata/1/CUSA00242/TEST_SLOT/hero.dat")==4);
    CHECK(fs::file_size(user/"savedata/1/CUSA00242/TEST_SLOT.sce_sys/param.bin")==1328);
    SearchCond cond={1,0,nullptr,nullptr,0,0}; DirName found[4]={}; SearchResult result={0,0,found,4};
    CHECK(!S("dyIhnXq-0SM#libSceSaveData",p(&cond),p(&result)) && result.hits==1 && result.count==1 && !std::strcmp(found[0].name,"TEST_SLOT"));
    m.mode=1; CHECK(!S(mount2,p(&m),p(&r)) && r.status==0); expect(guest.c_str(),"hero"); CHECK(!S(umount,p(r.point))); CHECK(!S(term));
}
static void memory(const fs::path &user) {
    CHECK(!S(init)); CHECK(!S(setup,1,4096,0)); char bytes[4]={'a','b','c','d'},out[4]={};
    CHECK(!S(setmem,1,p(bytes),4,4092)); CHECK(!S(getmem,1,p(out),4,4092)); CHECK(!std::memcmp(bytes,out,4));
    CHECK(S(getmem,1,p(out),UINT64_MAX,1)==0x809f0000u);
    CHECK(S(getmem,1,p(out),4,4093)==0x809f0000u);
    CHECK(!S(setup,1,128,0)); CHECK(fs::file_size(user/"savedata/1/CUSA00242.memory/memory.dat")==4096);
    CHECK(!S(setup,1,4096,0)); CHECK(!S(getmem,1,p(out),4,4092)); CHECK(!std::memcmp(bytes,out,4)); CHECK(!S(term));
}
int main(int argc,char **argv) {
    CHECK(argc==2); auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
    auto root=fs::temp_directory_path()/("sanc-fs-"+std::string(argv[1])+"-"+std::to_string(stamp));
    auto game=root/"game",update=root/"update",user=root/"user";
    CHECK(fs::create_directories(game)); CHECK(fs::create_directories(update)); CHECK(fs::create_directories(user));
    put(game/"base","base"); put(game/"both","old"); put(update/"both","new");
    set_lower(path(game)); runtime_file_configure(path(update).c_str(),path(user).c_str()); runtime_savedata_configure("CUSA00242");
    if(!std::strcmp(argv[1],"files")) files(); else if(!std::strcmp(argv[1],"saves")) saves(user); else if(!std::strcmp(argv[1],"memory")) memory(user); else CHECK(false);
    fs::remove_all(root); std::puts("filesystem fixture PASS");
}
