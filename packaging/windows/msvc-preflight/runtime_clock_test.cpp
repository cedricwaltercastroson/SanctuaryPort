// SPDX-License-Identifier: GPL-2.0-only
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <cstdlib>
#ifdef _MSC_VER
#define HOST
#else
#define HOST __attribute__((ms_abi))
#endif
extern "C" { uint64_t sanc_test_plain_hits=0; }
extern "C" HOST uintptr_t sanc_test_call_guest3(uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" uintptr_t sanc_native_extended_resolve(const char *,int);
extern "C" uintptr_t sanc_native_clock_resolve(const char *,int);
#define CHECK(e) do { if (!(e)) { std::fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#e); return 1; } } while (0)
static constexpr uint64_t epoch=UINT64_C(0xdcbffeff2bc000);
struct DateTime { uint16_t year,month,day,hour,minute,second; uint32_t microsecond; };
static_assert(sizeof(DateTime)==16);
struct Timeval { int64_t seconds,microseconds; };
struct Zone { int32_t minuteswest,dsttime; };
static uintptr_t p(const void *a) { return reinterpret_cast<uintptr_t>(a); }
static uint32_t call(const char *id,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0) {
    auto entry=sanc_native_extended_resolve(id,0);
    if (!entry) { std::fprintf(stderr,"Missing scoped import %s\n",id); std::exit(2); }
    return static_cast<uint32_t>(sanc_test_call_guest3(entry,a,b,c));
}
static int resolver() {
    const char *ids[]={"zO9UL3qIINQ#libSceRtc","bDEVVP4bTjQ#libSceRtc","8w-H19ip48I#libSceRtc","jMNwqYr4R-k#libSceRtc","ZPD1YOKI+Kw#libSceRtc","M1TvFst-jrM#libSceRtc","8Yr143yEnRo#libSceRtc","AxHBk3eat04#libSceRtc","ueega6v3GUw#libSceRtc","CyIK-i4XdgQ#libSceRtc","18B2NS1y9UU#libSceRtc","NxEI1KByvCI#libSceRtc","BtqmpTRXHgk#libSceRtc","07O525HgICs#libSceRtc","DwuHIlLGW8I#libSceRtc","AqVMssr52Rc#libSceRtc","jfRO0uTjtzA#libSceRtc","n5JiAJXsbcs#libSceRtc","n88vx3C5nW8#libkernel"};
    for (const auto id:ids) { CHECK(sanc_native_clock_resolve(id,0)); CHECK(sanc_native_extended_resolve(id,0)==sanc_native_clock_resolve(id,0)); CHECK(!sanc_native_extended_resolve(id,1)); }
    CHECK(sanc_native_extended_resolve("vNe1w4diLCs#libkernel",0));
    CHECK(!sanc_native_clock_resolve("vNe1w4diLCs#libkernel",0));
    CHECK(!sanc_native_extended_resolve("n88vx3C5nW8#libSceRtc",0));
    CHECK(!sanc_native_extended_resolve("sceRtcGetTick",0));
    CHECK(!sanc_native_extended_resolve(nullptr,0));
    return 0;
}
static int calendar() {
    DateTime date={2000,2,29,12,34,56,123456}, result={};
    uint64_t tick=0, other=0;
    CHECK(call("8w-H19ip48I#libSceRtc",p(&date),p(&tick))==0);
    CHECK(call("ueega6v3GUw#libSceRtc",p(&result),p(&tick))==0);
    CHECK(result.year==date.year && result.month==date.month && result.day==date.day && result.hour==date.hour && result.minute==date.minute && result.second==date.second && result.microsecond==date.microsecond);
    CHECK(call("CyIK-i4XdgQ#libSceRtc",2000,2,29)==2);
    CHECK(call("jMNwqYr4R-k#libSceRtc")==1000000);
    CHECK(call("AqVMssr52Rc#libSceRtc",p(&other),p(&tick),static_cast<uintptr_t>(-1))==0 && other==tick-1);
    CHECK(call("07O525HgICs#libSceRtc",p(&other),p(&tick),static_cast<uintptr_t>(-1))==0 && other==tick-1000000);
    CHECK(call("NxEI1KByvCI#libSceRtc",p(&other),p("1970-01-01T01:00:00.123456+01:00"))==0 && other==epoch+123456);
    CHECK(call("bDEVVP4bTjQ#libSceRtc",p(&result),0)==0 && result.year==1970 && result.month==1 && result.day==1);
    int64_t seconds=-1;
    CHECK(call("BtqmpTRXHgk#libSceRtc",p(&result),p(&seconds))==0 && seconds==0);
    date.year=1900; CHECK(call("8w-H19ip48I#libSceRtc",p(&date),p(&tick))==0x80B5000Au);
    CHECK(call("8w-H19ip48I#libSceRtc",0,p(&tick))==0x80B50002u);
    return 0;
}
static int filetime() {
    DateTime date={}, back={}; uint64_t ft=0;
    CHECK(call("n5JiAJXsbcs#libSceRtc",p(&date),UINT64_C(116444736000000000))==0);
    CHECK(date.year==1970 && date.month==1 && date.day==1);
    CHECK(call("jfRO0uTjtzA#libSceRtc",p(&date),p(&ft))==0 && ft==UINT64_C(116444736000000000));
    DateTime season={2099,12,31,1,2,3,456789};
    CHECK(call("jfRO0uTjtzA#libSceRtc",p(&season),p(&ft))==0);
    CHECK(call("n5JiAJXsbcs#libSceRtc",p(&back),ft)==0 && back.year==2099 && back.microsecond==456789);
    DateTime early={1600,12,31,0,0,0,0};
    CHECK(call("jfRO0uTjtzA#libSceRtc",p(&early),p(&ft))==0x80B50008u);
    return 0;
}
static int clock_test() {
    uint64_t before=0, after=0;
    CHECK(call("18B2NS1y9UU#libSceRtc",p(&before))==0);
    Timeval t={}; Zone z={};
    CHECK(call("n88vx3C5nW8#libkernel",p(&t),p(&z))==0);
    CHECK(call("zO9UL3qIINQ#libSceRtc",p(&after))==0);
    CHECK(t.microseconds>=0 && t.microseconds<1000000 && t.seconds>0);
    auto timestamp=epoch+static_cast<uint64_t>(t.seconds)*1000000+static_cast<uint64_t>(t.microseconds);
    // Realtime clocks can be adjusted. Use a tolerance for scheduling/precision.
    CHECK(timestamp+1000000>=before && timestamp<=after+1000000);
    CHECK(std::llabs(t.seconds-static_cast<int64_t>(std::time(nullptr)))<5);
    DateTime local={}; CHECK(call("ZPD1YOKI+Kw#libSceRtc",p(&local))==0 && local.year>=2020 && local.month>=1 && local.month<=12);
    uint64_t loc=0; CHECK(call("M1TvFst-jrM#libSceRtc",p(&after),p(&loc))==0);
    char text[64]={}; CHECK(call("AxHBk3eat04#libSceRtc",p(text),p(&after))==0 && std::strlen(text)>20);
    CHECK(call("DwuHIlLGW8I#libSceRtc",p(text),p(&after))==0 && text[10]=='T');
    return 0;
}
int main(int argc,char **argv) {
    if (argc!=2) return 2;
    if (!std::strcmp(argv[1],"resolver")) return resolver();
    if (!std::strcmp(argv[1],"calendar")) return calendar();
    if (!std::strcmp(argv[1],"filetime")) return filetime();
    if (!std::strcmp(argv[1],"clock")) return clock_test();
    return 2;
}
