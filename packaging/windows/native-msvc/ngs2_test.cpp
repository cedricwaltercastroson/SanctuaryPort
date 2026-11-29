// SPDX-License-Identifier: GPL-2.0-only
#include "ngs2/Ngs2Types.hpp"
#ifdef SANC_NATIVE_NGS2
#include "abi/native_guest_call.h"
#endif
#include <cstring>
#include <cstdio>
#include <cstdlib>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); std::exit(1); } } while(0)
#define ARG(x) ((uint64_t)(uintptr_t)(x))
extern "C" std::uintptr_t runtime_ngs2_resolve(const char*);
struct Export { const char *name; void *function; };
extern "C" std::uintptr_t runtime_lookup(const void* t,std::size_t n,const char* name) {
    const auto* table=static_cast<const Export*>(t);
    for (size_t i=0;i<n;i++) if (!std::strcmp(table[i].name,name)) return reinterpret_cast<uintptr_t>(table[i].function);
    return 0;
}
extern "C" int runtime_file_translate(const char*,char*,std::size_t) { return -1; }
static int allocations, frees;
extern "C" APS5_VABI int sanc_test_ngs_alloc(Ngs2ContextBufferInfo* b) {
    CHECK(b && b->user_data==0x12345678 && b->host_buffer_size>0);
    b->host_buffer=std::malloc(b->host_buffer_size); CHECK(b->host_buffer); ++allocations; return 0;
}
extern "C" APS5_VABI int sanc_test_ngs_free(Ngs2ContextBufferInfo* b) {
    CHECK(b && b->user_data==0x12345678 && b->host_buffer); std::free(b->host_buffer); ++frees; return 0;
}
#ifdef SANC_NATIVE_NGS2
extern "C" void sanc_test_remaining_call5(void);
extern "C" void sanc_test_ngs_alloc_guest(void), sanc_test_ngs_free_guest(void);
static int call(const char* n,uint64_t a=0,uint64_t b=0,uint64_t c=0,uint64_t d=0,uint64_t e=0) {
    uint64_t args[]={a,b,c,d,e}; const auto entry=runtime_ngs2_resolve(n); CHECK(entry);
    return static_cast<int>(sanc_guest_call3(ARG(sanc_test_remaining_call5),entry,ARG(args),0));
}
#else
static int call(const char* n,uint64_t a=0,uint64_t b=0,uint64_t c=0,uint64_t d=0,uint64_t e=0) {
    using Fn=int (APS5_VABI *)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
    const auto entry=runtime_ngs2_resolve(n); CHECK(entry); return reinterpret_cast<Fn>(entry)(a,b,c,d,e);
}
#endif
int main() {
    Ngs2BufferAllocator allocator{};
#ifdef SANC_NATIVE_NGS2
    allocator.alloc_handler=reinterpret_cast<Ngs2BufferAllocHandler>(ARG(sanc_test_ngs_alloc_guest));
    allocator.free_handler=reinterpret_cast<Ngs2BufferFreeHandler>(ARG(sanc_test_ngs_free_guest));
#else
    allocator.alloc_handler=sanc_test_ngs_alloc; allocator.free_handler=sanc_test_ngs_free;
#endif
    allocator.user_data=0x12345678;
    Ngs2ContextBufferInfo info{}; Ngs2Handle system=0,rack=0,voice=0;
    CHECK(call("sceNgs2SystemQueryBufferSize",0,ARG(&info))==0 && info.host_buffer_size>0);
    CHECK(call("sceNgs2SystemCreateWithAllocator",0,ARG(&allocator),ARG(&system))==0 && system && allocations==1);
    CHECK(call("sceNgs2RackCreateWithAllocator",system,SCE_NGS2_RACK_ID_MASTERING,0,ARG(&allocator),ARG(&rack))==0 && rack && allocations==2);
    CHECK(call("sceNgs2RackGetVoiceHandle",rack,0,ARG(&voice))==0 && voice);
    Ngs2Handle owner=0; uint32_t index=99;
    CHECK(call("sceNgs2VoiceGetOwner",voice,ARG(&owner),ARG(&index))==0 && owner==rack && index==0);
    CHECK(call("sceNgs2RackSetUserData",rack,0x7654321)==0);
    uintptr_t user=0; CHECK(call("sceNgs2RackGetUserData",rack,ARG(&user))==0 && user==0x7654321);
    CHECK(call("sceNgs2RackDestroy",rack,ARG(&info))==0 && frees==1);
    CHECK(call("sceNgs2SystemDestroy",system,ARG(&info))==0 && frees==2);
    CHECK(!runtime_ngs2_resolve("sceNgs2PanInit")); // was never exposed by PS4 resolver
    std::puts("NGS2 allocator, rack and voice lifecycle PASS");
}
