// SPDX-License-Identifier: GPL-2.0-only
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <chrono>
#include <atomic>
#include <limits>
extern "C" uintptr_t runtime_sema_resolve(const char *);
extern "C" uintptr_t runtime_rwlock_resolve(const char *);
extern "C" uintptr_t runtime_json_resolve(const char *);
extern "C" unsigned runtime_sema_waiters(uint32_t);
#if defined(_MSC_VER)
extern "C" uintptr_t sanc_test_call_guest6(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" int32_t sanc_test_call_guest_real(uintptr_t,void *,double);
#else
static uintptr_t sanc_test_call_guest6(uintptr_t entry,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f) {
    using Entry=uintptr_t (__attribute__((sysv_abi)) *)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
    return reinterpret_cast<Entry>(entry)(a,b,c,d,e,f);
}
static int32_t sanc_test_call_guest_real(uintptr_t entry,void *self,double x) {
    using Entry=int32_t (__attribute__((sysv_abi)) *)(void *,double);
    return reinterpret_cast<Entry>(entry)(self,x);
}
#endif
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); std::abort(); } } while (0)
static uintptr_t p(const void *a) { return reinterpret_cast<uintptr_t>(a); }
using Resolver=uintptr_t (*)(const char *);
static uintptr_t call(Resolver resolver,const char *nid,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t f=0) {
    auto addr=resolver(nid); CHECK(addr); return sanc_test_call_guest6(addr,a,b,c,d,e,f);
}
#define S(...) static_cast<uint32_t>(call(runtime_sema_resolve,__VA_ARGS__))
#define R(...) static_cast<uint32_t>(call(runtime_rwlock_resolve,__VA_ARGS__))
#define J(...) call(runtime_json_resolve,__VA_ARGS__)
static constexpr auto create="188x57JYp0g#libkernel", wait_sem="Zxa0VhQVTsk#libkernel", signal_sem="4czppHBiriw#libkernel", poll_sem="12wOHk8ywb0#libkernel", cancel_sem="4DM06U2BNEY#libkernel", delete_sem="R1Jvn8bSCW8#libkernel";
static constexpr auto ps_init="pDuPEf3m4fI#libkernel", ps_destroy="cDW233RAwWo#libkernel", ps_post="IKP8typ0QUk#libkernel", ps_wait="YCV5dGGBcCo#libkernel", ps_try="WBWzsRifCEA#libkernel", ps_timed="w5IHyvahg-o#libkernel";
static constexpr auto rw_init="6ULAa0fq4jA#libkernel", rw_destroy="BB+kb08Tl9A#libkernel", rw_read="Ox9i0c7L5w0#libkernel", rw_write="mqdNorrB+gI#libkernel", rw_tryread="XD3mDeybCnk#libkernel", rw_trywrite="bIHoZCTomsI#libkernel", rw_unlock="+L98PIbGttk#libkernel", rw_timedread="iPtZRWICjrM#libkernel", rw_timedwrite="adh--6nIqTk#libkernel";
static constexpr uint32_t invalid=0x80020016u,busy=0x80020010u,timeout=0x8002003cu,deadlock=0x8002000bu,missing=0x80020003u;
struct GuestTime { int64_t sec,nsec; };
static GuestTime after(std::chrono::milliseconds delay) {
    auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>((std::chrono::system_clock::now()+delay).time_since_epoch()).count();
    return {ns/1000000000,ns%1000000000};
}
static void enrolled(uint32_t id,unsigned count) {
    for (int i=0;i<2000;++i) { if (runtime_sema_waiters(id)==count) return; std::this_thread::sleep_for(std::chrono::milliseconds(1)); }
    CHECK(false);
}
static void sem_lifecycle() {
    uint32_t id=0,t=1000000; CHECK(!runtime_sema_resolve(nullptr)); CHECK(!runtime_sema_resolve("188x57JYp0g#libc"));
    CHECK(S(create,0,p("test"),1,0,1,0)==invalid);
    CHECK(S(create,p(&id),p("test"),1,2,1,0)==invalid);
    CHECK(S(create,p(&id),p("test"),1,2,3,0)==0);
    CHECK(S(wait_sem,id,2,p(&t))==0 && t==1000000);
    CHECK(S(poll_sem,id,1)==busy);
    t=0; CHECK(S(wait_sem,id,1,p(&t))==timeout);
    t=1000; CHECK(S(wait_sem,id,1,p(&t))==timeout && t==0);
    CHECK(S(signal_sem,id,4)==invalid && S(signal_sem,id,3)==0 && S(poll_sem,id,3)==0);
    int32_t count=-1; CHECK(S(cancel_sem,id,UINT32_MAX,p(&count))==0 && count==0);
    CHECK(S(poll_sem,id,2)==0 && S(delete_sem,id)==0 && S(delete_sem,id)==missing);
}
static void sem_concurrent() {
    uint32_t id=0; CHECK(S(create,p(&id),p("fifo"),2,0,3,0)==0);
    uint32_t a=99,b=99,ta=5000000,tb=5000000;
    std::thread first([&]{a=S(wait_sem,id,2,p(&ta));}); enrolled(id,1);
    std::thread second([&]{b=S(wait_sem,id,1,p(&tb));}); enrolled(id,2);
    CHECK(S(signal_sem,id,1)==0); second.join(); CHECK(b==0 && runtime_sema_waiters(id)==1 && S(poll_sem,id,1)==busy);
    CHECK(S(signal_sem,id,2)==0); first.join(); CHECK(a==0 && ta<=5000000);
    ta=tb=5000000;
    first=std::thread([&]{a=S(wait_sem,id,1,p(&ta));}); enrolled(id,1);
    second=std::thread([&]{b=S(wait_sem,id,1,p(&tb));}); enrolled(id,2);
    int32_t count=-1; CHECK(S(cancel_sem,id,0,p(&count))==0 && count==2);
    first.join(); second.join(); CHECK(a==0x80020055u && b==0x80020055u && ta==0 && tb==0);
    ta=5000000; first=std::thread([&]{a=S(wait_sem,id,1,p(&ta));}); enrolled(id,1);
    CHECK(S(delete_sem,id)==0); first.join(); CHECK(a==0x8002000du && ta==0);
}
static void sem_posix() {
    void *s=nullptr; CHECK(S(ps_init,p(&s),0,1)==0 && s);
    CHECK(S(ps_try,p(&s))==0 && S(ps_try,p(&s))==UINT32_MAX);
    GuestTime t=after(std::chrono::milliseconds(20)); CHECK(S(ps_timed,p(&s),p(&t))==UINT32_MAX);
    GuestTime bad={0,1000000000}; CHECK(S(ps_timed,p(&s),p(&bad))==UINT32_MAX);
    std::thread poster([&]{std::this_thread::sleep_for(std::chrono::milliseconds(20)); CHECK(S(ps_post,p(&s))==0);});
    CHECK(S(ps_wait,p(&s))==0); poster.join(); CHECK(S(ps_destroy,p(&s))==0 && !s);
    CHECK(S(ps_destroy,p(&s))==UINT32_MAX);
}
static void rw_lifecycle() {
    void *r=nullptr; CHECK(!runtime_rwlock_resolve(nullptr)); CHECK(!runtime_rwlock_resolve("6ULAa0fq4jA#libc"));
    CHECK(R(rw_init,0,0,0)==invalid); CHECK(R(rw_init,p(&r),0,p("test"))==0);
    CHECK(R(rw_read,p(&r))==0 && R(rw_read,p(&r))==0);
    CHECK(R(rw_trywrite,p(&r))==busy && R(rw_write,p(&r))==deadlock && R(rw_destroy,p(&r))==busy);
    CHECK(R(rw_unlock,p(&r))==0 && R(rw_unlock,p(&r))==0 && R(rw_unlock,p(&r))==0x80020001u);
    CHECK(R(rw_write,p(&r))==0 && R(rw_tryread,p(&r))==busy && R(rw_read,p(&r))==deadlock);
    CHECK(R(rw_unlock,p(&r))==0 && R(rw_destroy,p(&r))==0 && p(r)==1);
    CHECK(R(rw_read,p(&r))==invalid); r=nullptr;
    CHECK(R(rw_read,p(&r))==0 && R(rw_unlock,p(&r))==0 && R(rw_destroy,p(&r))==0);
}
static void rw_concurrent() {
    void *r=nullptr; CHECK(R(rw_read,p(&r))==0);
    std::atomic<bool> ready=false,release=false,done=false;
    std::thread reader([&]{ CHECK(R(rw_read,p(&r))==0); ready=true; while(!release) std::this_thread::yield(); CHECK(R(rw_unlock,p(&r))==0); });
    while(!ready) std::this_thread::yield(); CHECK(R(rw_unlock,p(&r))==0);
    std::thread writer([&]{CHECK(R(rw_trywrite,p(&r))==busy); ready=false; CHECK(R(rw_write,p(&r))==0); done=true; CHECK(R(rw_unlock,p(&r))==0);});
    while(ready) std::this_thread::yield(); CHECK(!done && R(rw_destroy,p(&r))==busy);
    release=true; reader.join(); writer.join(); CHECK(done && R(rw_destroy,p(&r))==0);
}
static void rw_timeouts() {
    void *r=nullptr; CHECK(R(rw_write,p(&r))==0);
    std::thread t([&]{ GuestTime end=after(std::chrono::milliseconds(20)),bad={0,1000000000},expired={0,0};
        CHECK(R(rw_timedread,p(&r),p(&end))==timeout); CHECK(R(rw_timedwrite,p(&r),p(&expired))==timeout);
        CHECK(R(rw_timedread,p(&r),p(&bad))==invalid && R(rw_unlock,p(&r))==0x80020001u); });
    t.join(); CHECK(R(rw_unlock,p(&r))==0);
    GuestTime bad={0,1000000000}; CHECK(R(rw_timedread,p(&r),p(&bad))==0); CHECK(R(rw_unlock,p(&r))==0 && R(rw_destroy,p(&r))==0);
}
// Use the real NID table, including scoped names, rather than accepting arbitrary symbol names.
struct Import { const char *nid,*symbol; };
static const Import imports[]={
#include "import_names.inc"
};
static const char *nid(const char *symbol) { for (auto &i:imports) if(!std::strcmp(i.symbol,symbol)) return i.nid; CHECK(false); return nullptr; }
static void json_roundtrip() {
    const char *set_real=nid("_ZN3sce4Json5Value3setEd");
    CHECK(!runtime_json_resolve(nullptr) && !runtime_json_resolve("BSmWDIkV4w4#libkernel") && !runtime_json_resolve("_ZN3sce4Json5Value3setEd"));
    void *v=nullptr,*text=nullptr,*parsed=nullptr;
    auto init=nid("_ZN3sce4Json5ValueC1Ev"),destroy=nid("_ZN3sce4Json5ValueD1Ev"),parse=nid("_ZN3sce4Json6Parser5parseERNS0_5ValueEPKcm"),serialize=nid("_ZN3sce4Json5Value9serializeERNS0_6StringE"),real=nid("_ZNK3sce4Json5Value7getRealEv"),element=nid("_ZNK3sce4Json5ValueixEm"),cstr=nid("_ZNK3sce4Json6String5c_strEv");
    J(init,p(&v)); auto addr=runtime_json_resolve(set_real); CHECK(addr);
    CHECK(sanc_test_call_guest_real(addr,&v,-1234.125)==0); CHECK(*reinterpret_cast<double *>(J(real,p(&v)))==-1234.125);
    J(nid("_ZN3sce4Json6StringC1Ev"),p(&text)); CHECK(static_cast<uint32_t>(J(serialize,p(&v),p(&text)))==0);
    const char *s=reinterpret_cast<const char *>(J(cstr,p(&text))); CHECK(!std::strcmp(s,"-1234.125"));
    J(init,p(&parsed)); CHECK(static_cast<uint32_t>(J(parse,p(&parsed),p(s),std::strlen(s)))==0);
    CHECK(*reinterpret_cast<double *>(J(real,p(&parsed)))==-1234.125);
    const char *array="[-2,1.5e1,true,null,\"\\u00e9\\ud83d\\ude00\"]";
    CHECK(static_cast<uint32_t>(J(parse,p(&parsed),p(array),std::strlen(array)))==0);
    CHECK(*reinterpret_cast<double *>(J(real,J(element,p(&parsed),1)))==15.0);
    CHECK(static_cast<uint32_t>(J(parse,p(&parsed),p("{"),1))!=0);
    CHECK(J(nid("_ZNK3sce4Json5Value5countEv"),p(&parsed))==5);
    J(destroy,p(&parsed)); J(destroy,p(&v)); J(nid("_ZN3sce4Json6StringD1Ev"),p(&text)); CHECK(!parsed && !v && !text);
}
int main(int argc,char **argv) {
    CHECK(argc==2);
    const char *mode=argv[1];
    if (!std::strcmp(mode,"sema-lifecycle")) sem_lifecycle();
    else if (!std::strcmp(mode,"sema-sixth-argument")) {
        uint32_t id=0;
        // Non-null options must reach the original production failure path.
        (void)S(create,p(&id),p("options"),1,0,1,p(&id)); return 99;
    }
    else if (!std::strcmp(mode,"sema-concurrent")) sem_concurrent();
    else if (!std::strcmp(mode,"sema-posix")) sem_posix();
    else if (!std::strcmp(mode,"rw-lifecycle")) rw_lifecycle();
    else if (!std::strcmp(mode,"rw-concurrent")) rw_concurrent();
    else if (!std::strcmp(mode,"rw-timeouts")) rw_timeouts();
    else if (!std::strcmp(mode,"json")) json_roundtrip();
    else return 2;
    std::printf("PASS: %s\n",mode); return 0;
}
