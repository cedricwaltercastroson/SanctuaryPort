// SPDX-License-Identifier: GPL-2.0-only
#include "runtime.h"
#include "abi/native_guest_call.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <pthread.h>
#endif
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL: %s at %d\n",#x,__LINE__); exit(1); } } while(0)
#define ARG(x) ((uint64_t)(uintptr_t)(x))
#define CALL(n,a,b,c) call(n,ARG(a),ARG(b),ARG(c))
#define ERR(n) ((uint32_t)(0x80020000u|(n)))
void sanc_test_core_destructor(void);
static uint64_t call(const char *name,uint64_t a,uint64_t b,uint64_t c) {
    uintptr_t p=runtime_resolve(name,0); CHECK(p); return sanc_guest_call3(p,a,b,c);
}
static void resolver(void) {
    runtime_start(0); CHECK(!runtime_resolve("8zTFvBIAIN8#libc",0));
    runtime_start(1);
    CHECK(!runtime_resolve(NULL,0)); CHECK(!runtime_resolve("unknown",0));
    CHECK(!runtime_resolve("8zTFvBIAIN8#libc",1)); CHECK(!runtime_resolve("8zTFvBIAIN8#bad",0));
    uint64_t *canary=(uint64_t *)runtime_resolve("f7uOxY9mM1U#libkernel",1);
    CHECK(canary && !(*canary&255));
    char text[8]={0}; CHECK(CALL("8zTFvBIAIN8#libc",text,'a',5)==ARG(text));
    CHECK(CALL("j4ViWNHEgww#libc",text,0,0)==5);
    uint64_t param[4]={1}; runtime_set_procparam(param);
    CHECK(CALL("959qrazPIrg#libkernel",0,0,0)==ARG(param));
    void *heap[2]={0}; CALL("p5EcQeEeJAE#libkernel",heap,0,0); CHECK(runtime_application_heap_api()==heap);
    static const unsigned char data[]={17,42}; runtime_set_libc_tls(data,2,16);
    uint64_t index[]={2,1}; unsigned char *tls=(unsigned char *)(uintptr_t)CALL("vNe1w4diLCs#libkernel",index,0,0);
    CHECK(*tls==42 && tls[1]==0);
    uint64_t guard=0; CHECK((uint32_t)CALL("3GPpjQdAMTw#libc",&guard,0,0)==1);
    CALL("9rAeANT2tyE#libc",&guard,0,0); CHECK((uint32_t)CALL("3GPpjQdAMTw#libc",&guard,0,0)==0);
    int a=0,b=0; CHECK((uint32_t)CALL("tsvEmnenz48#libc",sanc_test_core_destructor,&a,1)==0);
    CHECK((uint32_t)CALL("tsvEmnenz48#libc",sanc_test_core_destructor,&b,2)==0);
    runtime_finalize((void *)(uintptr_t)1); CHECK(a==1 && b==0);
    runtime_finalize(NULL); runtime_finalize(NULL); CHECK(a==1 && b==1);
    CHECK(runtime_resolve("n88vx3C5nW8#libkernel",0)==runtime_resolve("n88vx3C5nW8#libScePosix",0));
    int64_t timeval[2]={0}; CHECK((uint32_t)CALL("n88vx3C5nW8#libkernel",timeval,0,0)==0);
    CHECK(timeval[0]>0 && timeval[1]>=0 && timeval[1]<1000000);
    uint64_t tick=0;
    CHECK((uint32_t)CALL("18B2NS1y9UU#libSceRtc",&tick,0,0)==0);
    CHECK(tick>UINT64_C(62135596800000000));
}
static void mutex(void) {
    runtime_start(1); void *attr=NULL,*m=NULL;
    CHECK((uint32_t)CALL("F8bUHwAG284#libkernel",&attr,0,0)==0);
    CHECK((uint32_t)CALL("iMp8QpE+XO4#libkernel",&attr,2,0)==0);
    CHECK((uint32_t)CALL("cmo1RIYva9o#libkernel",&m,&attr,0)==0);
    CHECK(((uint32_t *)m)[8]==2); ((uint32_t *)m)[8]|=0x100;
    CHECK((uint32_t)CALL("9UK1vLZQft4#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("upoVrzMHFeE#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("2Of0f+3mhhE#libkernel",&m,0,0)==ERR(16));
    CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&m,0,0)==ERR(1));
    CHECK((uint32_t)CALL("2Of0f+3mhhE#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("9UK1vLZQft4#libkernel",&m,0,0)==ERR(22));
    CHECK((uint32_t)CALL("smWEktiyyG0#libkernel",&attr,0,0)==0);
    m=NULL; CHECK((uint32_t)CALL("7H0iTOciTLo#libScePosix",&m,0,0)==0);
    CHECK((uint32_t)CALL("7H0iTOciTLo#libkernel",&m,0,0)==11);
    CHECK((uint32_t)CALL("K-jXhbt2gn4#libkernel",&m,0,0)==16);
    CHECK((uint32_t)CALL("2Z+PpY6CaJg#libkernel",&m,0,0)==0);
    CHECK((uint32_t)CALL("ltCfaGr2JGE#libkernel",&m,0,0)==0);
}
typedef struct { void *m,*c; int ready; } Fixture;
#ifdef _WIN32
static unsigned __stdcall worker(void *arg)
#else
static void *worker(void *arg)
#endif
{
    Fixture *f=arg;
    if (f->ready==-1) {
        int64_t expired[2]={0,0};
        CHECK((uint32_t)CALL("upoVrzMHFeE#libkernel",&f->m,0,0)==ERR(16));
        CHECK((uint32_t)CALL("IafI2PxcPnQ#libkernel",&f->m,1000,0)==ERR(60));
#ifdef SANC_TEST_NATIVE_MUTEX
        CHECK((uint32_t)CALL("Io9+nTKXZtA#libkernel",&f->m,expired,0)==60);
#else
        (void)expired;
#endif
        CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&f->m,0,0)==ERR(1));
        return 0;
    }
    /* The main thread owns the lock until it begins its condition wait. */
    CHECK((uint32_t)CALL("9UK1vLZQft4#libkernel",&f->m,0,0)==0);
    f->ready=1;
    CHECK((uint32_t)CALL("kDh-NfxgMtE#libkernel",&f->c,0,0)==0);
    CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&f->m,0,0)==0);
    return 0;
}
static void condition(void) {
    runtime_start(1); Fixture f={0};
    CHECK((uint32_t)CALL("9UK1vLZQft4#libkernel",&f.m,0,0)==0);
    f.ready=-1;
#ifdef _WIN32
    HANDLE timed=(HANDLE)_beginthreadex(NULL,0,worker,&f,0,NULL); CHECK(timed);
    CHECK(WaitForSingleObject(timed,5000)==WAIT_OBJECT_0); CloseHandle(timed);
#else
    pthread_t timed; CHECK(!pthread_create(&timed,NULL,worker,&f)); CHECK(!pthread_join(timed,NULL));
#endif
    f.ready=0;
#ifdef _WIN32
    HANDLE t=(HANDLE)_beginthreadex(NULL,0,worker,&f,0,NULL); CHECK(t);
#else
    pthread_t t; CHECK(!pthread_create(&t,NULL,worker,&f));
#endif
    while(!f.ready) CHECK((uint32_t)CALL("BmMjYxmew1w#libkernel",&f.c,&f.m,5000000)==0);
    /* Timeout must reacquire the mutex and preserve the guest error domain. */
    CHECK((uint32_t)CALL("BmMjYxmew1w#libkernel",&f.c,&f.m,1000)==ERR(60));
    int64_t expired[2]={0,0}; CHECK((uint32_t)CALL("27bAgiJmOh0#libkernel",&f.c,&f.m,expired)==60);
    CHECK((uint32_t)CALL("tn3VlD0hG60#libkernel",&f.m,0,0)==0);
#ifdef _WIN32
    CHECK(WaitForSingleObject(t,5000)==WAIT_OBJECT_0); CloseHandle(t);
#else
    CHECK(!pthread_join(t,NULL));
#endif
    CHECK((uint32_t)CALL("g+PZd2hiacg#libkernel",&f.c,0,0)==0);
    CHECK((uint32_t)CALL("2Of0f+3mhhE#libkernel",&f.m,0,0)==0);
}
int main(int argc,char **argv) {
    CHECK(argc==2);
    if (!strcmp(argv[1],"resolver")) resolver();
    else if (!strcmp(argv[1],"mutex")) mutex();
    else if (!strcmp(argv[1],"condition")) condition();
    else CHECK(0);
    printf("PASS: %s\n",argv[1]); return 0;
}
