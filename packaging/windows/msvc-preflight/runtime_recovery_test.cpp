// SPDX-License-Identifier: GPL-2.0-only
#include "abi/native_recovery_contract.h"
#include <atomic>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>
#include <cstdint>
#include <cstdlib>
#if defined(_WIN32)
#include "abi/win_recovery.h"
#include "abi/win_guest_tls.h"
#include <intrin.h>
#endif
#define CHECK(e) do { if (!(e)) { std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#e); return 1; } } while (0)
static void SANC_RECOVERY_HOST normal(unsigned long long *,void *arg) { ++*static_cast<int *>(arg); }
static void SANC_RECOVERY_HOST jump(unsigned long long *buf,void *arg) { sanctuary_longjmp(buf,*static_cast<int *>(arg)); }
static void SANC_RECOVERY_HOST nested(unsigned long long *buf,void *arg) {
    int value=17;
    if (sanc_recovery_invoke(jump,&value)!=17) std::abort();
    sanctuary_longjmp(buf,*static_cast<int *>(arg));
}
extern "C" SANC_RECOVERY_HOST int sanc_recovery_registers();
static int roundtrip() {
    int value=0;
    CHECK(sanc_recovery_invoke(normal,&value)==0 && value==1);
    for (int i: {0,1,2,17,-1,-12345}) { value=i; CHECK(sanc_recovery_invoke(jump,&value)==(i?i:1)); }
    value=29; CHECK(sanc_recovery_invoke(nested,&value)==29);
    return 0;
}
static int threads() {
    std::atomic<unsigned> failures{0};
    std::vector<std::thread> workers;
    for (int i=0;i<8;++i) workers.emplace_back([&,i]{
        for (int j=0;j<500;++j) { int value=1+i*500+j; if (sanc_recovery_invoke(nested,&value)!=value) ++failures; }
    });
    for (auto &t:workers) t.join();
    CHECK(failures.load()==0); return 0;
}
#if defined(_WIN32)
// Use the real upstream TEB displacement, not a second mock TLS system.
static int teb() {
    uint32_t offset=sanc_guest_tcb_offset();
    CHECK(offset>=0x1480 && offset<0x1680 && (offset-0x1480)%8==0);
    uint64_t main_tcb=123;
    sanc_guest_tcb_set(&main_tcb);
    std::atomic<unsigned> failures{0}; std::vector<std::thread> workers;
    for (int i=0;i<8;++i) workers.emplace_back([&,i]{
        uint64_t own=static_cast<uint64_t>(i)+456;
        sanc_guest_tcb_set(&own);
        for (int j=0;j<3000;++j) {
            if (sanc_guest_tcb_offset()!=offset || __readgsqword(offset)!=reinterpret_cast<uintptr_t>(&own)) ++failures;
        }
        sanc_guest_tcb_set(nullptr);
    });
    for (auto &t:workers) t.join();
    CHECK(!failures.load()); CHECK(__readgsqword(offset)==reinterpret_cast<uintptr_t>(&main_tcb));
    sanc_guest_tcb_set(nullptr);
    return 0;
}
static thread_local unsigned long long *pending=nullptr;
static thread_local void *fault_page=nullptr;
extern "C" void sanc_recovery_fault_read(const void *);
static LONG CALLBACK recovery_handler(EXCEPTION_POINTERS *p) {
    auto *record=p->ExceptionRecord;
    if (pending && record->ExceptionCode==EXCEPTION_ACCESS_VIOLATION && record->NumberParameters>=2 && record->ExceptionInformation[0]==0 && record->ExceptionInformation[1]==reinterpret_cast<uintptr_t>(fault_page)) {
        auto *buffer=pending; pending=nullptr;
        sanc_redirect_recovery(p->ContextRecord,buffer,reinterpret_cast<uintptr_t>(sanctuary_longjmp));
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void SANC_RECOVERY_HOST recover_read(unsigned long long *buf,void *arg) {
    pending=buf; fault_page=arg;
    sanc_recovery_fault_read(arg);
    pending=nullptr;
}
static int veh() {
    void *page=VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_NOACCESS);
    CHECK(page);
    auto handler=AddVectoredExceptionHandler(1,recovery_handler);
    if (!handler) { VirtualFree(page,0,MEM_RELEASE); return 1; }
    const int value=sanc_recovery_invoke(recover_read,page);
    const bool cleared=pending==nullptr;
    fault_page=nullptr;
    RemoveVectoredExceptionHandler(handler); VirtualFree(page,0,MEM_RELEASE);
    CHECK(value==1 && cleared); return 0;
}
#endif
int main(int argc,char **argv) {
    if (argc!=2) return 2;
    if (!std::strcmp(argv[1],"roundtrip")) return roundtrip();
    if (!std::strcmp(argv[1],"threads")) return threads();
    if (!std::strcmp(argv[1],"registers")) return sanc_recovery_registers();
#if defined(_WIN32)
    if (!std::strcmp(argv[1],"teb")) return teb();
    if (!std::strcmp(argv[1],"veh")) return veh();
#endif
    return 2;
}
