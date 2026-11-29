// SPDX-License-Identifier: GPL-2.0-only
#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "runtime.h"
#include "abi/native_module.h"
#include "abi/import_symbols.h"
/* Only the production AJM builders are invoked. Decode tests require actual
 * FFmpeg libraries and are separate. No fixture enters production libraries. */
void sanc_guest_ajm_job_control(void);
void sanc_guest_ajm_job_run(void);
void sanc_guest_ajm_job_run_split(void);
SANC_MODULE_DEF uintptr_t sanc_test_guest_call10(uintptr_t entry,const uint64_t args[10]);
SANC_MODULE_DEF void *sanc_host_ajm_job_control(void *,uint32_t,uint64_t,void *,uint64_t,void *,uint64_t,void *);
SANC_MODULE_DEF void *sanc_host_ajm_job_run(void *,uint32_t,uint64_t,void *,uint64_t,void *,uint64_t,void *,uint64_t,void *);
typedef struct { void *address; uint64_t size; } TestAjmBuffer;
SANC_MODULE_DEF void *sanc_host_ajm_job_run_split(void *,uint32_t,uint64_t,const TestAjmBuffer *,uint64_t,const TestAjmBuffer *,uint64_t,void *,uint64_t,void *);
uintptr_t runtime_lookup(const RuntimeExport *table,size_t count,const char *name) {
    const char *symbol=sanc_import_symbol(name);
    for (size_t i=0;symbol && i<count;++i) if (!strcmp(symbol,table[i].name)) return (uintptr_t)table[i].function;
    return 0;
}
#define ARG(p) ((uint64_t)(uintptr_t)(p))
static void same(unsigned char *guest,unsigned char *host,uintptr_t end,void *expected) {
    size_t n=(unsigned char *)expected-host;
    assert(n>8 && n<=256 && end==(uintptr_t)(guest+n));
    assert(!memcmp(guest,host,n));
}
int main(void) {
    unsigned char guest[256]={0},host[256]={0},input[13]={0},output[29]={0},side[41]={0};
    void *ra=(void *)(uintptr_t)0x12345678;
    const uint32_t instance=0x123;
    const uint64_t flags=UINT64_C(0x600000000123);
    uint64_t args[10]={ARG(guest),instance,flags,ARG(input),sizeof(input),ARG(output),sizeof(output),ARG(ra),0,0};
    void *expected=sanc_host_ajm_job_control(host,instance,flags,input,sizeof(input),output,sizeof(output),ra);
    uintptr_t end=sanc_test_guest_call10((uintptr_t)sanc_guest_ajm_job_control,args);
    same(guest,host,end,expected);
    memset(guest,0,sizeof guest); memset(host,0,sizeof host);
    args[7]=ARG(side); args[8]=sizeof(side); args[9]=ARG(ra);
    expected=sanc_host_ajm_job_run(host,instance,flags,input,sizeof(input),output,sizeof(output),side,sizeof(side),ra);
    end=sanc_test_guest_call10((uintptr_t)sanc_guest_ajm_job_run,args);
    same(guest,host,end,expected);
    memset(guest,0,sizeof guest); memset(host,0,sizeof host);
    TestAjmBuffer in[]={{input,5},{input+5,8}},out[]={{output,12},{output+12,17}};
    args[3]=ARG(in); args[4]=2; args[5]=ARG(out); args[6]=2;
    expected=sanc_host_ajm_job_run_split(host,instance,flags,in,2,out,2,side,sizeof(side),ra);
    end=sanc_test_guest_call10((uintptr_t)sanc_guest_ajm_job_run_split,args);
    same(guest,host,end,expected);
    puts("AJM eight/ten-argument guest builders: ok"); return 0;
}
