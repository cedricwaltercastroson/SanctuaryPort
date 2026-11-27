// Synthetic fixed-signature tests only; no game code or runtime integration.
#include <cstdint>
#include <bit>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <type_traits>
#include <initializer_list>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define HOST_ABI
#else
// Local differential test harness uses Clang's Microsoft ABI on ELF.
#define HOST_ABI __attribute__((ms_abi))
#endif
using U = std::uint64_t;
struct Pair { U a, b; };
static_assert(sizeof(Pair) == 16 && std::is_trivially_copyable_v<Pair>);
constexpr U callback_magic = 0xABCDEF1234567890ULL;
constexpr U vararg_magic = 0xFEDCBA9876543210ULL;
extern "C" HOST_ABI double extended_mixed(U,double,U,double,U,double,U,double,U,double,U,double,U,double,U,double,double,double);
extern "C" HOST_ABI int extended_registers();
extern "C" HOST_ABI U extended_callback(U,double,U);
extern "C" HOST_ABI Pair extended_pair(Pair,U);
extern "C" HOST_ABI U extended_variadic(U,...);
extern "C" HOST_ABI U extended_bad_vararg_count(U,...);
extern "C" HOST_ABI void extended_unwind();
extern "C" HOST_ABI float extended_float(float,float,U,float,float);
static unsigned host_mixed_calls, host_vararg_calls;
extern "C" HOST_ABI double extended_host_mixed(U i1,double d1,U i2,double d2,U i3,double d3,U i4,double d4,U i5,double d5,U i6,double d6,U i7,double d7,U i8,double d8,double d9,double d10) {
    ++host_mixed_calls;
    if (!(i1==11 && i2==23 && i3==37 && i4==41 && i5==53 && i6==67 && i7==79 && i8==97 &&
          d1==1.25 && d2==-2.5 && d3==3.75 && d4==4.125 && d5==-5.5 && d6==6.25 && d7==7.875 && d8==-8.25 && d9==9.5 && d10==10.125)) return 0;
    // Nested host -> guest callback while the outer guest -> host frame is live.
    using Callback = decltype(&extended_callback);
    Callback volatile cb = &extended_callback;
    if (cb(101,-12.75,303) != callback_magic) return 0;
    return 123.625;
}
extern "C" HOST_ABI Pair extended_host_pair(Pair p,U salt) {
    return {p.a + salt, (p.b ^ salt) + p.a};
}
extern "C" HOST_ABI U extended_host_varargs(U tag,...) {
    ++host_vararg_calls;
#ifdef _WIN32
    va_list ap;
    va_start(ap,tag);
#else
    __builtin_ms_va_list ap;
    __builtin_ms_va_start(ap,tag);
#endif
    const double a=va_arg(ap,double);
    const U b=va_arg(ap,U);
    const double c=va_arg(ap,double);
    const U d=va_arg(ap,U);
    const double e=va_arg(ap,double);
#ifdef _WIN32
    va_end(ap);
#else
    __builtin_ms_va_end(ap);
#endif
    return tag==7 && a==1.25 && b==U{101} && c==-2.5 && d==U{303} && e==9.125 ? vararg_magic : 0;
}
extern "C" HOST_ABI float extended_host_float(float a,float b,U c,float d,float e) {
    return a==1.25f && b==-2.5f && c==99 && d==3.75f && std::bit_cast<std::uint32_t>(e)==0x80000000U ? -7.125f : 0.0f;
}
extern "C" HOST_ABI void extended_host_raise() {
#ifdef _WIN32
    RaiseException(0xE0420762UL,0,0,nullptr);
#endif
}
static bool mixed() {
    host_mixed_calls=0;
    const auto good=extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125);
    if (good!=123.625 || host_mixed_calls!=1) return false;
    // Perturb each argument separately; the guest must reject it before invoking the host.
    if (extended_mixed(0,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,0,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,0,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,0,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,0,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,0,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,0,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,0,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,0,-5.5,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,0,67,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,0,6.25,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,0,79,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,0,7.875,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,0,97,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,0,-8.25,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,0,9.5,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,0,10.125)!=0) return false;
    if (extended_mixed(11,1.25,23,-2.5,37,3.75,41,4.125,53,-5.5,67,6.25,79,7.875,97,-8.25,9.5,0)!=0) return false;
    return host_mixed_calls==1;
}
static bool single_float() { return extended_float(1.25f,-2.5f,99,3.75f,-0.0f)==-7.125f && extended_float(1.25f,-2.5f,99,3.75f,0.0f)==0.0f; }
static bool registers() { return extended_registers()==1; }
static bool callback() { return extended_callback(101,-12.75,303)==callback_magic && extended_callback(101,-12.5,303)==0; }
static bool aggregate() {
    for (const Pair p : {Pair{17,91},Pair{0xFEDCBA9876543210ULL,0x0123456789ABCDEFULL},Pair{0,0}}) {
        constexpr U salt=0x1234567890ABCDEFULL;
        const Pair q=extended_pair(p,salt);
        if (q.a!=p.a+salt || q.b!=(p.b^salt)+p.a) return false;
    }
    return true;
}
static bool variadic() {
    host_vararg_calls=0;
    const U good=extended_variadic(U{7},1.25,U{101},-2.5,U{303},9.125);
    const U bad=extended_variadic(U{7},1.25,U{101},-2.5,U{303},9.5);
    const U bad_count=extended_bad_vararg_count(U{7},1.25,U{101},-2.5,U{303},9.125);
    return good==vararg_magic && bad==0 && bad_count==0 && host_vararg_calls==2;
}
#ifdef _WIN32
// Actual Windows SEH propagation across MASM frames with unwind metadata.
// No C++ objects requiring destruction in this function.
static bool unwind() {
    __try { extended_unwind(); }
    __except(GetExceptionCode()==0xE0420762UL ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) { return true; }
    return false;
}
#endif
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    const char* name=argv[1];
    bool ok=false;
    if (!std::strcmp(name,"mixed")) ok=mixed();
    else if (!std::strcmp(name,"float")) ok=single_float();
    else if (!std::strcmp(name,"registers")) ok=registers();
    else if (!std::strcmp(name,"callback")) ok=callback();
    else if (!std::strcmp(name,"aggregate")) ok=aggregate();
    else if (!std::strcmp(name,"variadic")) ok=variadic();
#ifdef _WIN32
    else if (!std::strcmp(name,"unwind")) ok=unwind();
#endif
    else { std::fprintf(stderr,"Unknown test: %s\n",name); return 2; }
    std::printf("Extended ABI %s: %s\n",name,ok?"PASS":"FAIL");
    return ok?0:1;
}
