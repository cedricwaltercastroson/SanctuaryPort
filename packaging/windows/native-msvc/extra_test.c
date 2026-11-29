// SPDX-License-Identifier: GPL-2.0-only
/* Test-only host endpoints. No renderer substitute is included in production. */
#include "runtime.h"
#include "gpu/sanctuarygpu.h"
#ifdef SANC_TEST_REMAINING_NATIVE
#include "abi/native_guest_call.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s line %d\n",#x,__LINE__); exit(1); } } while(0)
#define ARG(x) ((uint64_t)(uintptr_t)(x))
#define ERR(n) (0x80020000u|(n))
uintptr_t runtime_lookup(const RuntimeExport *table,size_t count,const char *name) {
    for (size_t i=0;i<count;i++) if (!strcmp(table[i].name,name)) return (uintptr_t)table[i].function;
    return 0;
}
static int32_t guest_errno;
int32_t *runtime_errno(void) { return &guest_errno; }
int32_t runtime_guest_errno(int n) { return n; }
const char *runtime_thread_name(void *h) { (void)h; return "test"; }
uint64_t runtime_memory_flexible_available(void) { return 123456; }
unsigned char *runtime_image_base(void) { return NULL; }
const char *runtime_file_user_dir(void) { return "."; }
int runtime_file_mount(const char *guest,const char *host) { (void)guest;(void)host; return -1; }
int64_t runtime_file_getdents(int fd,char *buffer,uint64_t size,int64_t *base) { (void)fd;(void)buffer;(void)size;(void)base; return -9; }
int sanctuarygpu_png_decode(const void *png,uint64_t size,void *out,uint64_t out_size,uint32_t pitch,uint32_t *w,uint32_t *h) {
    (void)png;(void)size;(void)out;(void)out_size;(void)pitch;(void)w;(void)h; CHECK(0); return 0;
}
#ifdef SANC_TEST_REMAINING_NATIVE
void sanc_test_remaining_call5(void);
static uint64_t call(const char *name,uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e) {
    uint64_t args[]={a,b,c,d,e}; uintptr_t p=runtime_extra_resolve(name); CHECK(p);
    return sanc_guest_call3(ARG(sanc_test_remaining_call5),p,ARG(args),0);
}
#else
static uint64_t call(const char *name,uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e) {
    typedef uint64_t (ABI *Fn)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
    uintptr_t p=runtime_extra_resolve(name); CHECK(p); return ((Fn)p)(a,b,c,d,e);
}
#endif
/* The genuine rwlock module is linked in both paths. */
#define CALL(n,a,b,c,d,e) ((uint32_t)call(n,ARG(a),ARG(b),ARG(c),ARG(d),ARG(e)))
static void events(void) {
    void *f=NULL; uint64_t bits=0; uint32_t timeout=0; int32_t waiters=-1;
    CHECK(CALL("sceKernelCreateEventFlag",&f,"test",0x20,0x4,0)==0 && f);
    CHECK(CALL("sceKernelPollEventFlag",f,0x4,0x21,&bits,0)==0 && bits==4);
    CHECK(CALL("sceKernelPollEventFlag",f,0x4,1,&bits,0)==ERR(16) && bits==0);
    CHECK(CALL("sceKernelWaitEventFlag",f,0x8,1,&bits,&timeout)==ERR(60) && timeout==0);
    CHECK(CALL("sceKernelSetEventFlag",f,0x18,0,0,0)==0);
    timeout=1000;
    CHECK(CALL("sceKernelWaitEventFlag",f,0x8,0x22,&bits,&timeout)==0 && bits==0x18);
    CHECK(CALL("sceKernelCancelEventFlag",f,0x20,&waiters,0,0)==0 && waiters==0);
    CHECK(CALL("sceKernelPollEventFlag",f,0x20,1,&bits,0)==0 && bits==0x20);
    CHECK(CALL("sceKernelDeleteEventFlag",f,0,0,0,0)==0);
    CHECK(CALL("sceKernelSetEventFlag",f,1,0,0,0)==ERR(3));
}
static void contracts(void) {
    void *rw=NULL; uint64_t available=0;
    CHECK(CALL("pthread_rwlock_init",&rw,0,0,0,0)==0 && rw);
    CHECK(CALL("pthread_rwlock_rdlock",&rw,0,0,0,0)==0);
    CHECK(CALL("pthread_rwlock_unlock",&rw,0,0,0,0)==0);
    CHECK(CALL("pthread_rwlock_wrlock",&rw,0,0,0,0)==0);
    CHECK(CALL("pthread_rwlock_unlock",&rw,0,0,0,0)==0);
    CHECK(CALL("pthread_rwlock_destroy",&rw,0,0,0,0)==0);
    CHECK(CALL("sceKernelAvailableFlexibleMemorySize",&available,0,0,0,0)==0 && available==123456);
    CHECK(CALL("socket",0,0,0,0,0)==UINT32_MAX && guest_errno==50);
    CHECK(CALL("sceHttpGetAllResponseHeaders",0,0,0,0,0)==0x80431063u);
    unsigned char uuid[16]; CHECK(CALL("sceKernelUuidCreate",uuid,0,0,0,0)==0);
    CHECK((uuid[6]&0xf0)==0x40 && (uuid[8]&0xc0)==0x80);
    int64_t ts[2]={0,0}, remain[2]={-1,-1};
    CHECK(CALL("_nanosleep",ts,remain,0,0,0)==0 && remain[0]==0 && remain[1]==0);
    CHECK(!runtime_extra_resolve("unimplemented"));
}
int main(void) { events(); contracts(); puts("extra event and service contracts PASS"); return 0; }
