/* Kernel semaphores: 32-bit IDs, counted tokens and FIFO waiters.
 * Priority-ordered semaphores are approximated by FIFO order. */
#define _GNU_SOURCE
#if defined(SANC_NATIVE_SEMA)
#include "abi/native_module.h"
#define MOD_DEF SANC_MODULE_DEF
#define MOD_IMPL(name) sanc_host_sema_##name
#define MOD_ENTRY(name) sanc_guest_sema_##name
#define SANC_EXPORT(name, arity) void sanc_guest_sema_##name(void);
#include "abi/sema_exports.inc"
#undef SANC_EXPORT
#else
#include "runtime.h"
#define MOD_DEF static ABI
#define MOD_IMPL(name) name
#define MOD_ENTRY(name) name
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(SANC_NATIVE_SEMA)
#include "abi/native_wait.h"
#else
#include <pthread.h>
#endif
#include <errno.h>
#include <time.h>
#ifndef SANC_NATIVE_SEMA
#define SancWaitMutex pthread_mutex_t
#define SancWaitCond pthread_cond_t
#define SANC_WAIT_MUTEX_INIT PTHREAD_MUTEX_INITIALIZER
#define sanc_wait_lock pthread_mutex_lock
#define sanc_wait_unlock pthread_mutex_unlock
#define sanc_wait_wait pthread_cond_wait
#define sanc_wait_timedwait pthread_cond_timedwait
#define sanc_wait_signal pthread_cond_signal
#define sanc_wait_cond_destroy pthread_cond_destroy
#define sanc_wait_mutex_destroy pthread_mutex_destroy
#endif
#define ERR(n) ((int32_t)(UINT32_C(0x80020000)|(n)))
typedef struct Waiter {
    int32_t need, result;
    int done;
    SancWaitCond event;
    struct Waiter *next;
} Waiter;
typedef struct Sema {
    uint32_t id, attr;
    int32_t count, initial, maximum;
    unsigned active;
    int deleted;
    Waiter *first;
    struct Sema *next;
} Sema;
static SancWaitMutex lock=SANC_WAIT_MUTEX_INIT;
static Sema *registry;
static uint32_t next_id=1;
static size_t created, deleted, acquired, signaled, timed_out;
static Sema *find(uint32_t id) {
    for (Sema *s=registry;s;s=s->next) if (s->id==id) return s;
    return NULL;
}
static void host_check(int e) {
    if (e) { fprintf(stderr,"STOP: semaphore host error %d\n",e); exit(21); }
}
/* Waits use this clock for their deadlines. winpthreads condition variables accept only
 * CLOCK_REALTIME (pthread_condattr_setclock(CLOCK_MONOTONIC) fails with EINVAL). */
#ifdef _WIN32
#define WAIT_CLOCK CLOCK_REALTIME
#else
#define WAIT_CLOCK CLOCK_MONOTONIC
#endif
static uint64_t now_ns(void) {
#ifdef SANC_NATIVE_SEMA
    return sanc_wait_now_ns();
#else
    struct timespec t;
    if (clock_gettime(WAIT_CLOCK,&t)) { perror("clock_gettime"); exit(1); }
    return (uint64_t)t.tv_sec*1000000000+(uint64_t)t.tv_nsec;
#endif
}
MOD_DEF int32_t MOD_IMPL(sem_create)(uint32_t *out,const char *name,uint32_t attr,
                              int32_t initial,int32_t maximum,const void *options) {
    if (!out || !name || attr>2 || initial<0 || maximum<=0 || initial>maximum) return ERR(22);
    if (options) { fputs("STOP: semaphore options are not implemented\n",stderr); exit(21); }
    Sema *s=calloc(1,sizeof(*s));
    if (!s) return ERR(12);
    sanc_wait_lock(&lock);
    if (next_id==UINT32_MAX) { sanc_wait_unlock(&lock); free(s); return ERR(28); }
    s->id=next_id++; s->attr=attr; s->count=s->initial=initial; s->maximum=maximum;
    s->next=registry; registry=s; *out=s->id; ++created;
    printf("Runtime: semaphore id=%u, attr=%u, initial=%d, max=%d\n",s->id,attr,initial,maximum);
    sanc_wait_unlock(&lock);
    return 0;
}
static int32_t wait_count(uint32_t id,int32_t need,uint32_t *timeout,int block) {
    sanc_wait_lock(&lock);
    Sema *s=find(id);
    int32_t result=0;
    if (!s) result=ERR(3);
    else if (need<=0 || need>s->maximum) result=ERR(22);
    else if (s->count>=need) { s->count-=need; ++acquired; }
    else if (!block) result=ERR(16);
    else if (timeout && !*timeout) { result=ERR(60); ++timed_out; }
    else {
        /* Priority-ordered semaphores (attr 2) are served FIFO: there is no
           PS4 priority scheduler, host threads run at equal priority. */
        if (getenv("SANCTUARY_TRACE_SEMA")) fprintf(stderr,"Runtime: blocking wait on semaphore %u (need %d, count %d)\n",id,need,s->count); /* deadlock diagnosis */
        Waiter w={.need=need};
#ifdef SANC_NATIVE_SEMA
        host_check(sanc_wait_cond_init(&w.event));
#else
        pthread_condattr_t attr;
        host_check(pthread_condattr_init(&attr));
        host_check(pthread_condattr_setclock(&attr,WAIT_CLOCK));
        host_check(pthread_cond_init(&w.event,&attr));
        host_check(pthread_condattr_destroy(&attr));
#endif
        Waiter **tail=&s->first;
        while (*tail) tail=&(*tail)->next;
        *tail=&w; ++s->active;
        uint64_t deadline=timeout ? now_ns()+(uint64_t)*timeout*1000 : 0;
        struct timespec end={.tv_sec=(time_t)(deadline/1000000000),.tv_nsec=(long)(deadline%1000000000)};
        while (!w.done) {
            int e=timeout ? sanc_wait_timedwait(&w.event,&lock,&end) : sanc_wait_wait(&w.event,&lock);
            if (e==ETIMEDOUT && !w.done) {
                Waiter **p=&s->first;
                while (*p!=&w) p=&(*p)->next;
                *p=w.next; w.result=ERR(60); w.done=1; ++timed_out;
            } else if (e!=ETIMEDOUT) host_check(e);
        }
        result=w.result;
        if (!result) ++acquired;
        if (timeout) {
            uint64_t now=now_ns();
            *timeout=result ? 0 : (uint32_t)(now>=deadline ? 0 : (deadline-now)/1000);
        }
        host_check(sanc_wait_cond_destroy(&w.event));
        if (!--s->active && s->deleted) free(s);
    }
    sanc_wait_unlock(&lock);
    return result;
}
MOD_DEF int32_t MOD_IMPL(sem_wait)(uint32_t id,int32_t need,uint32_t *timeout) { return wait_count(id,need,timeout,1); }
MOD_DEF int32_t MOD_IMPL(sem_poll)(uint32_t id,int32_t need) { return wait_count(id,need,NULL,0); }
MOD_DEF int32_t MOD_IMPL(sem_signal)(uint32_t id,int32_t count) {
    sanc_wait_lock(&lock);
    Sema *s=find(id);
    int32_t result=0;
    if (!s) result=ERR(3);
    else if (count<=0 || count>s->maximum-s->count) result=ERR(22);
    else {
        s->count+=count; ++signaled;
        Waiter **p=&s->first;
        while (*p) {
            Waiter *w=*p;
            if (w->need>s->count) { p=&w->next; continue; }
            s->count-=w->need; *p=w->next; w->done=1;
            host_check(sanc_wait_signal(&w->event));
        }
    }
    sanc_wait_unlock(&lock);
    return result;
}
static int32_t wake_all(Sema *s,int32_t result) {
    int32_t count=0;
    while (s->first) {
        Waiter *w=s->first; s->first=w->next;
        w->result=result; w->done=1; ++count;
        host_check(sanc_wait_signal(&w->event));
    }
    return count;
}
MOD_DEF int32_t MOD_IMPL(sem_cancel)(uint32_t id,int32_t count,int32_t *waiters) {
    sanc_wait_lock(&lock);
    Sema *s=find(id);
    int32_t result=0;
    if (!s) result=ERR(3);
    else if (count>s->maximum) result=ERR(22);
    else {
        int32_t n=wake_all(s,ERR(85));
        if (waiters) *waiters=n;
        s->count=count<0 ? s->initial : count;
    }
    sanc_wait_unlock(&lock);
    return result;
}
MOD_DEF int32_t MOD_IMPL(sem_delete)(uint32_t id) {
    sanc_wait_lock(&lock);
    Sema **p=&registry;
    while (*p && (*p)->id!=id) p=&(*p)->next;
    if (!*p) { sanc_wait_unlock(&lock); return ERR(3); }
    Sema *s=*p; *p=s->next; s->deleted=1; ++deleted;
    wake_all(s,ERR(13));
    if (!s->active) free(s);
    sanc_wait_unlock(&lock);
    return 0;
}
/* POSIX semaphores (sem_init ... sem_destroy, Diablo III 1.47): the guest's sem_t holds a pointer
 * to a host counter. They return 0, or -1 (errno is not reported). */
typedef struct { SancWaitMutex lock; SancWaitCond more; uint32_t count; } PosixSem;
typedef struct { int64_t sec, nsec; } SemTimespec;
MOD_DEF int32_t MOD_IMPL(posix_sem_init)(PosixSem **sem,int32_t shared,uint32_t value) {
    (void)shared;
    if (!sem) return -1;
    PosixSem *p=calloc(1,sizeof(*p));
    if (!p) return -1;
#ifdef SANC_NATIVE_SEMA
    if (sanc_wait_mutex_init(&p->lock)) { free(p); return -1; }
    if (sanc_wait_cond_init(&p->more)) { sanc_wait_mutex_destroy(&p->lock); free(p); return -1; }
#else
    pthread_mutex_init(&p->lock,NULL); pthread_cond_init(&p->more,NULL);
#endif
    p->count=value; *sem=p;
    return 0;
}
MOD_DEF int32_t MOD_IMPL(posix_sem_destroy)(PosixSem **sem) {
    if (!sem || !*sem) return -1;
    sanc_wait_cond_destroy(&(*sem)->more); sanc_wait_mutex_destroy(&(*sem)->lock);
    free(*sem); *sem=NULL;
    return 0;
}
MOD_DEF int32_t MOD_IMPL(posix_sem_post)(PosixSem **sem) {
    if (!sem || !*sem) return -1;
    PosixSem *p=*sem;
    sanc_wait_lock(&p->lock); ++p->count; sanc_wait_signal(&p->more); sanc_wait_unlock(&p->lock);
    return 0;
}
/* abs: CLOCK_REALTIME deadline, NULL waits forever; try: no wait at all. */
static int32_t posix_sem_take(PosixSem **sem,const SemTimespec *abs,int try) {
    if (!sem || !*sem) return -1;
    PosixSem *p=*sem;
    int result=0;
    sanc_wait_lock(&p->lock);
    while (!p->count && !result) {
        if (try) result=-1;
        else if (abs) {
            const struct timespec end={(time_t)abs->sec,(long)abs->nsec};
#ifdef SANC_NATIVE_SEMA
            if (abs->nsec<0 || abs->nsec>=1000000000) { result=-1; continue; }
            int e=sanc_wait_timedwait(&p->more,&p->lock,&end);
            if (e && !p->count) result=-1;
#else
            if (sanc_wait_timedwait(&p->more,&p->lock,&end)==ETIMEDOUT && !p->count) result=-1;
#endif
        } else {
#ifdef SANC_NATIVE_SEMA
            if (sanc_wait_wait(&p->more,&p->lock)) result=-1;
#else
            sanc_wait_wait(&p->more,&p->lock);
#endif
        }
    }
    if (!result) --p->count;
    sanc_wait_unlock(&p->lock);
    return result;
}
MOD_DEF int32_t MOD_IMPL(posix_sem_wait)(PosixSem **sem) { return posix_sem_take(sem,NULL,0); }
MOD_DEF int32_t MOD_IMPL(posix_sem_trywait)(PosixSem **sem) { return posix_sem_take(sem,NULL,1); }
MOD_DEF int32_t MOD_IMPL(posix_sem_timedwait)(PosixSem **sem,const SemTimespec *abs) { return posix_sem_take(sem,abs,0); }

/* Read-only test/diagnostic snapshot, not exposed to guest code. */
unsigned runtime_sema_waiters(uint32_t id) {
    sanc_wait_lock(&lock);
    Sema *s=find(id); unsigned n=0;
    if (s) for (Waiter *w=s->first;w;w=w->next) ++n;
    sanc_wait_unlock(&lock);
    return n;
}
uintptr_t runtime_sema_resolve(const char *name) {
#ifdef SANC_NATIVE_SEMA
    if (!name) return 0;
#endif
    if (!strcmp(name,"188x57JYp0g#libkernel")) return (uintptr_t)MOD_ENTRY(sem_create);
    if (!strcmp(name,"Zxa0VhQVTsk#libkernel")) return (uintptr_t)MOD_ENTRY(sem_wait);
    if (!strcmp(name,"4czppHBiriw#libkernel")) return (uintptr_t)MOD_ENTRY(sem_signal);
    if (!strcmp(name,"12wOHk8ywb0#libkernel")) return (uintptr_t)MOD_ENTRY(sem_poll);
    if (!strcmp(name,"4DM06U2BNEY#libkernel")) return (uintptr_t)MOD_ENTRY(sem_cancel);
    if (!strcmp(name,"R1Jvn8bSCW8#libkernel")) return (uintptr_t)MOD_ENTRY(sem_delete);
    if (!strcmp(name,"pDuPEf3m4fI#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_init);
    if (!strcmp(name,"cDW233RAwWo#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_destroy);
    if (!strcmp(name,"IKP8typ0QUk#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_post);
    if (!strcmp(name,"YCV5dGGBcCo#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_wait);
    if (!strcmp(name,"WBWzsRifCEA#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_trywait);
    if (!strcmp(name,"w5IHyvahg-o#libkernel")) return (uintptr_t)MOD_ENTRY(posix_sem_timedwait);
    return 0;
}
void runtime_sema_report(void) {
    sanc_wait_lock(&lock);
    printf("Runtime: semaphores created=%zu, deleted=%zu, acquired=%zu, signals=%zu, timeouts=%zu\n",
           created,deleted,acquired,signaled,timed_out);
    sanc_wait_unlock(&lock);
}

