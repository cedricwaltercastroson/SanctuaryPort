/* System services for an offline, single-user console:
 *   - one local user (id 1) who is logged in but not signed in to PSN;
 *   - network cable unplugged: NetCtl disconnected, sockets unavailable;
 *   - common dialogs complete immediately (no UI is drawn yet);
 *   - the whole package is installed (PlayGo reports every chunk local).
 * Every entry here is an explicit contract; unknown functions still stop. */
#define _GNU_SOURCE
#include "runtime.h"
#if defined(SANC_NATIVE_SERVICES)
#include "abi/native_module.h"
#define MOD_DEF SANC_MODULE_DEF
#define MOD_ENTRY(n) sanc_guest_services_##n
void sanc_guest_services_user_initialize(void);
void sanc_guest_services_user_terminate(void);
void sanc_guest_services_user_initial(void);
void sanc_guest_services_user_list(void);
void sanc_guest_services_user_register_callback(void);
void sanc_guest_services_user_unregister_callback(void);
void sanc_guest_services_user_name(void);
void sanc_guest_services_user_event(void);
void sanc_guest_services_system_param(void);
void sanc_guest_services_system_status(void);
void sanc_guest_services_system_event(void);
void sanc_guest_services_hide_splash(void);
void sanc_guest_services_safe_area(void);
void sanc_guest_services_disable_music_player(void);
void sanc_guest_services_launch_browser(void);
void sanc_guest_services_net_init(void);
void sanc_guest_services_net_term(void);
void sanc_guest_services_net_errno_loc(void);
void sanc_guest_services_net_pool_create(void);
void sanc_guest_services_net_pool_destroy(void);
void sanc_guest_services_net_unreachable(void);
void sanc_guest_services_net_epoll_create(void);
void sanc_guest_services_net_epoll_destroy(void);
void sanc_guest_services_net_resolver_create(void);
void sanc_guest_services_net_resolver_destroy(void);
void sanc_guest_services_net_htons(void);
void sanc_guest_services_net_ntohs(void);
void sanc_guest_services_net_htonl(void);
void sanc_guest_services_net_ntohl(void);
void sanc_guest_services_net_pton(void);
void sanc_guest_services_net_ntop(void);
void sanc_guest_services_netctl_state(void);
void sanc_guest_services_netctl_info(void);
void sanc_guest_services_netctl_register(void);
void sanc_guest_services_netctl_check(void);
void sanc_guest_services_netctl_unregister(void);
void sanc_guest_services_netctl_nat(void);
void sanc_guest_services_lib_init_id(void);
void sanc_guest_services_ok_void(void);
void sanc_guest_services_http_fail(void);
void sanc_guest_services_http_object(void);
void sanc_guest_services_http_epoll(void);
void sanc_guest_services_http_wait(void);
void sanc_guest_services_np_state(void);
void sanc_guest_services_np_signed_out(void);
void sanc_guest_services_np_register(void);
void sanc_guest_services_np_register_void(void);
void sanc_guest_services_np_request(void);
void sanc_guest_services_np_request_ctx(void);
void sanc_guest_services_np_poll(void);
void sanc_guest_services_np_compare(void);
void sanc_guest_services_voice_port(void);
void sanc_guest_services_voice_read(void);
void sanc_guest_services_voice_write(void);
void sanc_guest_services_voice_info(void);
void sanc_guest_services_common_init(void);
void sanc_guest_services_msg_init(void);
void sanc_guest_services_msg_open(void);
void sanc_guest_services_msg_status(void);
void sanc_guest_services_msg_term(void);
void sanc_guest_services_msg_close(void);
void sanc_guest_services_msg_progress(void);
void sanc_guest_services_msg_result(void);
void sanc_guest_services_save_init(void);
void sanc_guest_services_save_open(void);
void sanc_guest_services_save_status(void);
void sanc_guest_services_save_term(void);
void sanc_guest_services_save_close(void);
void sanc_guest_services_save_progress(void);
void sanc_guest_services_save_result(void);
void sanc_guest_services_save_ready(void);
void sanc_guest_services_profile_result(void);
void sanc_guest_services_ime_init(void);
void sanc_guest_services_ime_status(void);
void sanc_guest_services_ime_result(void);
void sanc_guest_services_ime_term(void);
void sanc_guest_services_trophy_unlock(void);
void sanc_guest_services_trophy_context(void);
void sanc_guest_services_trophy_handle(void);
void sanc_guest_services_trophy_register(void);
void sanc_guest_services_trophy_game_info(void);
void sanc_guest_services_trophy_info(void);
void sanc_guest_services_trophy_unlock_state(void);
void sanc_guest_services_trophy_release(void);
void sanc_guest_services_playgo_init(void);
void sanc_guest_services_playgo_open(void);
void sanc_guest_services_playgo_chunk_ids(void);
void sanc_guest_services_playgo_locus(void);
void sanc_guest_services_playgo_speed(void);
void sanc_guest_services_playgo_get_speed(void);
void sanc_guest_services_playgo_progress(void);
void sanc_guest_services_playgo_todo(void);
void sanc_guest_services_playgo_close(void);
void sanc_guest_services_playgo_terminate(void);
void sanc_guest_services_playgo_get_languages(void);
void sanc_guest_services_playgo_set_languages(void);
void sanc_guest_services_discmap_on_hdd(void);
void sanc_guest_services_discmap_8a82(void);
void sanc_guest_services_mouse_open(void);
void sanc_guest_services_mouse_read(void);
void sanc_guest_services_mouse_close(void);
void sanc_guest_services_audio_in_open(void);
void sanc_guest_services_party_ok(void);
void sanc_guest_services_dialog_unavailable(void);
void sanc_guest_services_netctl_result(void);
void sanc_guest_services_voice_no_port(void);
void sanc_guest_services_pool_stats(void);
#include "abi/services_host_names.h"
#else
#define MOD_DEF static ABI
#define MOD_ENTRY(n) n
#endif

#include "gpu/sanctuarygpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(SANC_NATIVE_SERVICES) && defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#include "abi/native_media_host.h"
#else
#include <pthread.h>
#endif
#include <time.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#endif

#define USER_ID 1
#define MAX_USER_ID 4 /* local co-op players 2..4 are logged in per runtime_pad_users() */
#define ORBIS_OK 0
#define USER_INVALID_ARGUMENT ((int32_t)0x80960005)
#define USER_NO_EVENT ((int32_t)0x80960007)
#define SYSTEM_NO_EVENT ((int32_t)0x80A10004)
#define SYSTEM_PARAMETER ((int32_t)0x80A10003)
#define NET_CTL_NOT_CONNECTED ((int32_t)0x80412108)
#define NET_CTL_INVALID_ADDR ((int32_t)0x80412107)
#define NP_SIGNED_OUT ((int32_t)0x80550006)
#define NP_INVALID_ARGUMENT ((int32_t)0x80550003)
#define NET_ENETUNREACH ((int32_t)0x80410133)
#define NET_EINVAL ((int32_t)0x80410116)
#define HTTP_NETWORK ((int32_t)0x80431063)
#define DIALOG_NOT_INITIALIZED ((int32_t)0x80B80003)
#define PLAYGO_BAD_HANDLE ((int32_t)0x80B20009)
#define PLAYGO_BAD_POINTER ((int32_t)0x80B2000A)
#define PLAYGO_BAD_SIZE ((int32_t)0x80B2000B)
#define PLAYGO_BAD_CHUNK ((int32_t)0x80B2000C)
#define AUDIO_IN_NOT_OPENED ((int32_t)0x80260109)
#define TROPHY_INVALID ((int32_t)0x80551604)
#define TROPHY_INVALID_ID ((int32_t)0x8055160A)
#define TROPHY_ALREADY_UNLOCKED ((int32_t)0x8055160C)

static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static int next_id=1;
static int new_id(void) { pthread_mutex_lock(&lock); int id=next_id++; pthread_mutex_unlock(&lock); return id; }
static void note(const char *what) { printf("Runtime: %s\n",what); }

/* ---- UserService ---- */
static int login_event_pending=1;
static unsigned users_reported; /* bit N: the game knows user N (2..4) is logged in */
MOD_DEF int32_t user_initialize(const void *params) { (void)params; note("UserService initialized (user 1 logged in)"); return 0; }
MOD_DEF int32_t user_terminate(void) { return 0; }
MOD_DEF int32_t user_initial(int32_t *id) { if (!id) return USER_INVALID_ARGUMENT; *id=USER_ID; return 0; }
MOD_DEF int32_t user_list(int32_t *ids) {
    if (!ids) return USER_INVALID_ARGUMENT;
    const unsigned mask=runtime_pad_users();
    pthread_mutex_lock(&lock);
    users_reported=mask; /* the game knows it now */
    pthread_mutex_unlock(&lock);
    ids[0]=USER_ID;
    for (int u=2;u<=MAX_USER_ID;++u) ids[u-1]=mask & (1u<<u) ? u : -1;
    return 0;
}
/* The next user (2..4) that logged in or out since the game last heard: its id, *login 1 for a
 * login; 0 when none changed. */
static int user_changed(int *login) {
    const unsigned mask=runtime_pad_users();
    pthread_mutex_lock(&lock);
    const unsigned diff=mask^users_reported;
    int user=0;
    for (int u=2;u<=MAX_USER_ID && !user;++u) if (diff & (1u<<u)) user=u;
    if (user) users_reported^=1u<<user;
    pthread_mutex_unlock(&lock);
    if (!user) return 0;
    *login=(mask>>user)&1;
    printf("Runtime: user %d logged %s\n",user,*login ? "in" : "out");
    return user;
}
/* The game learns about logins from a callback (sceUserServiceRegisterEventCallback). The pad
 * module calls runtime_user_events from player 1's pad read; logins are checked about twice a
 * second, and the callback runs there, on that game thread. A joining player's profile list
 * (runtime_profiles.c) is driven from there on every read. */
#ifdef SANC_NATIVE_SERVICES
#include "abi/native_guest_call.h"
/* Stored guest function address; never invoke it via a host function pointer. */
typedef void (*UserEventCallback)(const int32_t *event,void *arg);
#else
typedef ABI void (*UserEventCallback)(const int32_t *event,void *arg);
#endif
static UserEventCallback user_callback;
static void *user_callback_arg;
MOD_DEF int32_t user_register_callback(UserEventCallback callback,void *arg) {
    pthread_mutex_lock(&lock); user_callback=callback; user_callback_arg=arg; pthread_mutex_unlock(&lock);
    return 0;
}
MOD_DEF int32_t user_unregister_callback(void) {
    pthread_mutex_lock(&lock); user_callback=NULL; pthread_mutex_unlock(&lock);
    return 0;
}
void runtime_user_events(void) {
    static unsigned calls;
    pthread_mutex_lock(&lock);
    UserEventCallback callback=user_callback; void *arg=user_callback_arg;
    pthread_mutex_unlock(&lock);
    runtime_profile_prompts();
    if (!callback || ++calls%30) return;
    int login, user;
    while ((user=user_changed(&login))) {
        const int32_t event[2]={login ? 0 : 1,user}; /* LOGIN / LOGOUT */
#ifdef SANC_NATIVE_SERVICES
        sanc_guest_call3((uintptr_t)callback,(uintptr_t)event,(uintptr_t)arg,0);
#else
        callback(event,arg);
#endif
    }
}
/* Each user's name is that of the profile in its seat (runtime_profiles.c; the launcher's
 * Player section, GitHub #23, #86, #93): at most 16 bytes of UTF-8, as a PS4 user name. */
MOD_DEF int32_t user_name(int32_t id,char *name,uint64_t size) {
    if (id<USER_ID || id>MAX_USER_ID || !name) return USER_INVALID_ARGUMENT;
    char text[RUNTIME_PROFILE_NAME_SIZE];
    runtime_profile_name(id,text);
    if (strlen(text)+1>size) return (int32_t)0x8096000a; /* BUFFER_TOO_SHORT */
    strcpy(name,text); return 0;
}
MOD_DEF int32_t user_event(int32_t *event) {
    if (!event) return USER_INVALID_ARGUMENT;
    pthread_mutex_lock(&lock);
    int pending=login_event_pending; login_event_pending=0;
    pthread_mutex_unlock(&lock);
    if (pending) { event[0]=0; event[1]=USER_ID; return 0; } /* LOGIN */
    /* Users 2..4 log in and out with their gamepads. */
    int login;
    const int user=user_changed(&login);
    if (!user) return USER_NO_EVENT;
    event[0]=login ? 0 : 1; event[1]=user; /* LOGIN / LOGOUT */
    return 0;
}

/* ---- SystemService ---- */
static int language(void) { const char *v=getenv("SANCTUARY_LANGUAGE"); return v ? atoi(v) : 1; }
MOD_DEF int32_t system_param(int32_t id,int32_t *value) {
    if (!value) return SYSTEM_PARAMETER;
    switch (id) {
    case 1: *value=language(); break;           /* language (1 = English US, 8 = Russian) */
    case 2: *value=1; break;                    /* date format DD/MM/YYYY */
    case 3: *value=1; break;                    /* 24-hour clock */
#ifdef _WIN32
    case 4: *value=(int32_t)(compat_utc_offset(time(NULL))/60); break;
#else
    case 4: { time_t now=time(NULL); struct tm t; localtime_r(&now,&t); *value=(int32_t)(t.tm_gmtoff/60); break; }
#endif
    case 5: *value=0; break;                    /* summer time */
    case 7: *value=0; break;                    /* parental level off */
    case 1000: *value=1; break;                 /* enter button = cross */
    default: fprintf(stderr,"STOP: unsupported system parameter %d\n",id); exit(21);
    }
    return 0;
}
/* System events. One ENTITLEMENT_UPDATE is sent once AppContent is up and add-ons are installed:
 * Diablo III 1.47 lists its add-ons (and so unlocks the Necromancer) only on that event, which a
 * PS4 sends when the licenses are loaded; 1.00 listed them at start on its own. */
#define EVENT_ENTITLEMENT_UPDATE 0x10000003
static int entitlement_event_sent;
static int pending_event(void) {
    pthread_mutex_lock(&lock);
    const int pending=!entitlement_event_sent;
    pthread_mutex_unlock(&lock);
    return pending && runtime_content_addons_ready() ? EVENT_ENTITLEMENT_UPDATE : 0;
}
MOD_DEF int32_t system_status(unsigned char *status) {
    if (!status) return SYSTEM_PARAMETER;
    memset(status,0,12); /* no overlay, foreground, normal CPU mode */
    const int32_t events=pending_event() ? 1 : 0;
    memcpy(status,&events,4); /* event_num */
    return 0;
}
MOD_DEF int32_t system_event(void *event) {
    if (!event) return SYSTEM_PARAMETER;
    const int32_t type=pending_event();
    if (!type) return SYSTEM_NO_EVENT;
    pthread_mutex_lock(&lock); entitlement_event_sent=1; pthread_mutex_unlock(&lock);
    memset(event,0,256);
    memcpy(event,&type,4);
    note("SystemService: entitlement update event sent (installed add-ons)");
    return 0;
}
MOD_DEF int32_t hide_splash(void) { note("SystemService: splash screen hidden"); return 0; }
MOD_DEF int32_t safe_area(float *info) { if (!info) return SYSTEM_PARAMETER; *info=1.0f; return 0; } /* full screen */
MOD_DEF int32_t disable_music_player(void) { return 0; }
MOD_DEF int32_t launch_browser(void) { note("SystemService: web browser request ignored (offline)"); return 0; }

/* ---- NetCtl / Net / Http / Ssl: no network ---- */
static int32_t net_errno;
MOD_DEF int32_t net_init(void) { return 0; }
MOD_DEF int32_t net_term(void) { return 0; }
MOD_DEF int32_t *net_errno_loc(void) { return &net_errno; }
MOD_DEF int32_t net_pool_create(const char *name,int size,int flags) { (void)name; (void)size; (void)flags; return new_id(); }
MOD_DEF int32_t net_pool_destroy(int id) { (void)id; return 0; }
MOD_DEF int32_t net_unreachable(void) { net_errno=51; return NET_ENETUNREACH; }
MOD_DEF int32_t net_epoll_create(const char *name,int flags) { (void)name; (void)flags; return new_id(); }
MOD_DEF int32_t net_epoll_destroy(int id) { (void)id; return 0; }
MOD_DEF int32_t net_resolver_create(const char *name,int pool,int flags) { (void)name; (void)pool; (void)flags; return new_id(); }
MOD_DEF int32_t net_resolver_destroy(int id) { (void)id; return 0; }
MOD_DEF uint16_t net_htons(uint16_t v) { return htons(v); }
MOD_DEF uint16_t net_ntohs(uint16_t v) { return ntohs(v); }
MOD_DEF uint32_t net_htonl(uint32_t v) { return htonl(v); }
MOD_DEF uint32_t net_ntohl(uint32_t v) { return ntohl(v); }
MOD_DEF int32_t net_pton(int af,const char *src,void *dst) {
    if (af!=2) { net_errno=47; return NET_EINVAL; }
    return inet_pton(AF_INET,src,dst);
}
MOD_DEF const char *net_ntop(int af,const void *src,char *dst,uint32_t size) {
    if (af!=2) { net_errno=47; return NULL; }
    return inet_ntop(AF_INET,src,dst,size);
}
MOD_DEF int32_t netctl_state(int32_t *state) { if (!state) return NET_CTL_INVALID_ADDR; *state=0; return 0; }
MOD_DEF int32_t netctl_info(int code,void *info) { (void)code; (void)info; return NET_CTL_NOT_CONNECTED; }
MOD_DEF int32_t netctl_register(void *cb,void *arg,int32_t *cid) { (void)cb; (void)arg; if (!cid) return NET_CTL_INVALID_ADDR; *cid=new_id(); return 0; }
MOD_DEF int32_t netctl_check(void) { return 0; }
MOD_DEF int32_t netctl_unregister(int cid) { (void)cid; return 0; }
MOD_DEF int32_t netctl_nat(uint32_t *info) {
    if (!info) return NET_CTL_INVALID_ADDR;
    info[1]=0; info[2]=3; info[3]=0; /* stun failed, NAT type 3, no mapped address */
    return 0;
}
MOD_DEF int32_t lib_init_id(void) { return new_id(); }
MOD_DEF int32_t ok_void(void) { return 0; }
MOD_DEF int32_t http_fail(void) { return HTTP_NETWORK; }
/* Objects are created so setup code proceeds; any transfer fails as unplugged. */
MOD_DEF int32_t http_object(void) { return new_id(); }
MOD_DEF int32_t http_epoll(int32_t ctx,void **handle) {
    (void)ctx;
    if (!handle) return (int32_t)0x80431077; /* HTTP INVALID_VALUE */
    *handle=(void *)(uintptr_t)(0x100+new_id()); return 0;
}
MOD_DEF int32_t http_wait(void *handle,void *events,int32_t max,int64_t timeout) {
    (void)handle; (void)events; (void)max;
#ifdef _WIN32
    if (timeout>0) compat_sleep_ns((uint64_t)timeout*1000);
#else
    if (timeout>0) { struct timespec t={timeout/1000000,(timeout%1000000)*1000}; nanosleep(&t,NULL); }
#endif
    return 0; /* no events: nothing is in flight */
}

/* ---- NP (PSN): signed out ---- */
MOD_DEF int32_t np_state(int32_t user,int32_t *state) {
    if (!state) return NP_INVALID_ARGUMENT;
    (void)user; *state=1; /* SIGNED_OUT */
    return 0;
}
MOD_DEF int32_t np_signed_out(void) { return NP_SIGNED_OUT; }
MOD_DEF int32_t np_register(void *cb,void *arg) { (void)cb; (void)arg; return new_id(); }
MOD_DEF void np_register_void(void *cb,void *arg) { (void)cb; (void)arg; }
MOD_DEF int32_t np_request(const void *param) { (void)param; return new_id(); }
MOD_DEF int32_t np_request_ctx(int32_t ctx,const void *param) { (void)ctx; (void)param; return new_id(); }
MOD_DEF int32_t np_poll(int32_t request,int32_t *result) { (void)request; if (result) *result=NP_SIGNED_OUT; return 0; }
MOD_DEF int32_t np_compare(const void *a,const void *b) {
    if (!a || !b) return NP_INVALID_ARGUMENT;
    return memcmp(a,b,16) ? (int32_t)0x80550609 : 0; /* NP_UTIL NOT_MATCH */
}

/* ---- Voice chat: ports exist, carry no audio ---- */
MOD_DEF int32_t voice_port(void *param,uint32_t *port) { (void)param; if (!port) return (int32_t)0x8029000b; *port=(uint32_t)new_id(); return 0; }
MOD_DEF int32_t voice_read(uint32_t port,void *data,uint32_t *size) { (void)port; (void)data; if (size) *size=0; return 0; }
MOD_DEF int32_t voice_write(uint32_t port,const void *data,uint32_t *size) { (void)port; (void)data; (void)size; return 0; }
MOD_DEF int32_t voice_info(uint32_t port,uint32_t *info) {
    (void)port;
    if (!info) return (int32_t)0x8029000b;
    memset(info,0,40); /* type, state=unconnected, no bytes available */
    return 0;
}

/* ---- Common dialogs: nothing is displayed; an opened dialog finishes. ---- */
typedef struct { const char *name; int initialized, status; uint32_t button; } Dialog;
static Dialog dialogs[]={{"CommonDialog",0,0,0},{"MsgDialog",0,0,0},{"SaveDataDialog",0,0,0},
                         {"NpProfileDialog",0,0,0},{"NpCommerceDialog",0,0,0},{"ImeDialog",0,0,0}};
#define DIALOG_RUNNING 2
#define DIALOG_FINISHED 3
#define DIALOG_NOT_FINISHED ((int32_t)0x80B80005)
#define DIALOG_PARAM_INVALID ((int32_t)0x80B8000A)
#define DIALOG_NOT_RUNNING ((int32_t)0x80B8000B)
#define DIALOG_ARG_NULL ((int32_t)0x80B8000D)
#define DIALOG_NOT_SUPPORTED ((int32_t)0x80B8000F)
MOD_DEF int32_t common_init(void) { return 0; }
static int32_t dialog_init(int i) {
    if (dialogs[i].initialized) return (int32_t)0x80B80004;
    dialogs[i].initialized=1; dialogs[i].status=1; return 0;
}
static int32_t dialog_open(int i) {
    if (!dialogs[i].initialized) return DIALOG_NOT_INITIALIZED;
    printf("Runtime: %s opened; completed immediately (no dialog UI yet)\n",dialogs[i].name);
    dialogs[i].status=DIALOG_FINISHED; dialogs[i].button=1; return 0; /* OK / YES */
}
/* A progress bar shows the game's own work: it runs until the game closes it. */
static int32_t dialog_open_progress(int i) {
    if (!dialogs[i].initialized) return DIALOG_NOT_INITIALIZED;
    printf("Runtime: %s progress bar opened (runs until closed)\n",dialogs[i].name);
    dialogs[i].status=DIALOG_RUNNING; dialogs[i].button=0; return 0;
}
static int32_t dialog_close(int i) {
    if (dialogs[i].status!=DIALOG_RUNNING) return DIALOG_NOT_RUNNING;
    dialogs[i].status=DIALOG_FINISHED; return 0;
}
static int32_t dialog_progress(int i, uint32_t target) {
    if (dialogs[i].status!=DIALOG_RUNNING) return DIALOG_NOT_RUNNING;
    return target ? DIALOG_PARAM_INVALID : 0;
}
/* Result: result (OK), button, reserved; SaveDataDialog's begins with the mode. */
static int32_t dialog_result(int i, unsigned char *out, size_t offset) {
    if (dialogs[i].status!=DIALOG_FINISHED) return DIALOG_NOT_FINISHED;
    if (!out) return DIALOG_ARG_NULL;
    uint32_t values[2]={0,dialogs[i].button};
    memcpy(out+offset,values,8);
    return 0;
}
static int32_t dialog_status(int i) { return dialogs[i].status; }
static int32_t dialog_term(int i) {
    if (!dialogs[i].initialized) return DIALOG_NOT_INITIALIZED;
    dialogs[i].initialized=0; dialogs[i].status=0; return 0;
}
#define DIALOG(tag,i) \
    MOD_DEF int32_t tag##_init(void) { return dialog_init(i); } \
    MOD_DEF int32_t tag##_open(const void *p) { (void)p; return dialog_open(i); } \
    MOD_DEF int32_t tag##_status(void) { return dialog_status(i); } \
    MOD_DEF int32_t tag##_term(void) { return dialog_term(i); }
DIALOG(profile,3) DIALOG(commerce,4)
/* OrbisMsgDialogParam: BaseParam (48 bytes), size, mode (2 = progress bar).
 * OrbisSaveDataDialogParam: BaseParam, int32 size, mode (5 = progress bar). */
static int32_t dialog_open_mode(int i, const unsigned char *param, size_t mode_offset, uint32_t progress_mode) {
    if (!param) return DIALOG_ARG_NULL;
    uint32_t mode; memcpy(&mode,param+mode_offset,4);
    return mode==progress_mode ? dialog_open_progress(i) : dialog_open(i);
}
MOD_DEF int32_t msg_init(void) { return dialog_init(1); }
MOD_DEF int32_t msg_open(const unsigned char *p) { return dialog_open_mode(1,p,56,2); }
MOD_DEF int32_t msg_status(void) { return dialog_status(1); }
MOD_DEF int32_t msg_term(void) { return dialog_term(1); }
MOD_DEF int32_t msg_close(void) { return dialog_close(1); }
MOD_DEF int32_t msg_progress(uint32_t target, uint32_t value) { (void)value; return dialog_progress(1,target); }
MOD_DEF int32_t msg_result(unsigned char *out) { return dialog_result(1,out,0); }
/* SaveDataDialog. OrbisSaveDataDialogParam: BaseParam (48), size, mode @52, dispType @56,
 * animParam @64, items @72, ..., userData @112. SaveDialogItems: userId @0, titleId @8,
 * dirName @16 (32-byte names), dirNameNum @24, newItem @32 (title @0), focusPos @40.
 * A list (mode 1) is shown for the player to choose; every other mode answers for the
 * first listed save. The result names the chosen save ("" = the new item). */
#define SAVE_MODE_LIST 1
#define SAVE_RESULT_CANCELED 1
static struct {
    uint32_t mode, result;
    void *user_data;
    char dirs[32][32];
    int dir_count, has_new, choosing;
} save_dialog;
static char save_labels[33][200], save_icons[33][720];
static void save_label(char *out, size_t size, const char *dir) {
    unsigned char param[RUNTIME_SAVE_PARAM_SIZE];
    if (runtime_savedata_param(USER_ID,dir,param)) { snprintf(out,size,"%s",dir); return; }
    int64_t mtime; memcpy(&mtime,param+1288,8);
    time_t t=(time_t)mtime; struct tm tm;
#ifdef _WIN32
    localtime_s(&tm,&t);
#else
    localtime_r(&t,&tm);
#endif
    char when[32]; strftime(when,sizeof(when),"%Y-%m-%d %H:%M",&tm);
    const char *title=(const char *)param, *subtitle=(const char *)param+128;
    /* Title, subtitle and date on their own lines, beside the save's picture. */
    snprintf(out,size,"%.60s\n%.60s%s%s",title[0] ? title : dir,subtitle,subtitle[0] ? "\n" : "",when);
}
MOD_DEF int32_t save_init(void) { return dialog_init(2); }
MOD_DEF int32_t save_open(const unsigned char *p) {
    if (!p) return DIALOG_ARG_NULL;
    if (!dialogs[2].initialized) return DIALOG_NOT_INITIALIZED;
    runtime_profile_yield(); /* a joining player's profile list gives the overlay to the game */
    memset(&save_dialog,0,sizeof(save_dialog));
    memcpy(&save_dialog.mode,p+52,4);
    memcpy(&save_dialog.user_data,p+112,8);
    const unsigned char *items; memcpy(&items,p+72,8);
    if (items) {
        const char *dirs; uint32_t count; const void *new_item;
        memcpy(&dirs,items+16,8); memcpy(&count,items+24,4); memcpy(&new_item,items+32,8);
        for (uint32_t i=0;dirs && i<count && save_dialog.dir_count<32;++i)
            if (dirs[i*32]) memcpy(save_dialog.dirs[save_dialog.dir_count++],dirs+i*32,31);
        save_dialog.has_new=new_item!=NULL;
    }
    if (save_dialog.mode!=SAVE_MODE_LIST) return dialog_open_mode(2,p,52,5);
    const char *labels[33], *icons[33]; int n=0;
    if (save_dialog.has_new) { snprintf(save_labels[n],sizeof(save_labels[n]),"New save"); labels[n]=save_labels[n]; icons[n]=NULL; ++n; }
    for (int i=0;i<save_dialog.dir_count;++i) {
        save_label(save_labels[n],sizeof(save_labels[n]),save_dialog.dirs[i]); labels[n]=save_labels[n];
        icons[n]=runtime_savedata_icon(USER_ID,save_dialog.dirs[i],save_icons[n],sizeof(save_icons[n])) ? NULL : save_icons[n];
        ++n;
    }
    uint32_t type; memcpy(&type,p+56,4);
    const char *title=type==1 ? "Save game" : type==2 ? "Load game" : "Delete save";
    if (!n || !sanctuarygpu_choice_begin(title,labels,icons,n,0)) {
        printf("Runtime: SaveDataDialog list (%s): %s\n",title,n ? "no window, cancelled" : "no saves, cancelled");
        save_dialog.result=SAVE_RESULT_CANCELED;
        dialogs[2].status=DIALOG_FINISHED; dialogs[2].button=0;
        return 0;
    }
    printf("Runtime: SaveDataDialog list (%s): %d entries shown\n",title,n);
    save_dialog.choosing=1;
    dialogs[2].status=DIALOG_RUNNING;
    return 0;
}
MOD_DEF int32_t save_status(void) {
    if (save_dialog.choosing) {
        int choice=sanctuarygpu_choice_poll();
        if (choice!=-1) {
            save_dialog.choosing=0;
            dialogs[2].status=DIALOG_FINISHED;
            if (choice<0) { save_dialog.result=SAVE_RESULT_CANCELED; dialogs[2].button=0; }
            else {
                int dir=choice-save_dialog.has_new;
                /* The chosen save goes first; the new item has no name. */
                if (dir>=0) memcpy(save_dialog.dirs[0],save_dialog.dirs[dir],32);
                else save_dialog.dirs[0][0]=0;
                save_dialog.dir_count=dir>=0 || save_dialog.dir_count ? 1 : 0;
                dialogs[2].button=1;
            }
            printf("Runtime: SaveDataDialog list: %s%s\n",choice<0 ? "cancelled" : "chose ",
                   choice<0 ? "" : save_dialog.dirs[0][0] ? save_dialog.dirs[0] : "new save");
        }
    }
    return dialog_status(2);
}
MOD_DEF int32_t save_term(void) { return dialog_term(2); }
MOD_DEF int32_t save_close(void) { return dialog_close(2); }
MOD_DEF int32_t save_progress(uint32_t target, uint32_t rate) { (void)rate; return dialog_progress(2,target); }
/* OrbisSaveDataDialogResult: mode, result, buttonId, dirName* @16, param* @24, userData @32. */
MOD_DEF int32_t save_result(unsigned char *out) {
    int32_t r=dialog_result(2,out,4);
    if (r) return r;
    memcpy(out,&save_dialog.mode,4);
    memcpy(out+4,&save_dialog.result,4);
    char *dir; unsigned char *param;
    memcpy(&dir,out+16,8); memcpy(&param,out+24,8);
    const char *name=save_dialog.dir_count && !save_dialog.result ? save_dialog.dirs[0] : "";
    if (dir) { memset(dir,0,32); memcpy(dir,name,strnlen(name,31)); }
    if (param && name[0]) runtime_savedata_param(USER_ID,name,param);
    memcpy(out+32,&save_dialog.user_data,8);
    return 0;
}
MOD_DEF int32_t save_ready(void) { return 1; }
MOD_DEF int32_t profile_result(void *result) { if (result) memset(result,0,4); return 0; }
/* ImeDialog: text typed on the keyboard into the game window (title bar shows it).
 * OrbisImeDialogParam: user, type, languages(8), enter label, method, filter,
 * option, max length, char16 buffer, position, alignment, placeholder, title. */
typedef struct {
    int32_t user; uint32_t type; uint64_t languages; uint32_t enter_label, input_method;
    void *filter; uint32_t option, max_length; uint16_t *buffer;
    float x, y; uint32_t halign, valign; const uint16_t *placeholder, *title; int8_t reserved[16];
} ImeParam;
static struct { int running, finished, end_status; uint16_t *buffer; uint32_t max_length; } ime;
static size_t utf16_to_utf8(const uint16_t *in, size_t limit, char *out, size_t size) {
    size_t n=0;
    for (size_t i=0; in && i<limit && in[i] && n+4<size; ++i) {
        uint32_t c=in[i];
        if (c>=0xD800 && c<0xDC00 && i+1<limit && in[i+1]>=0xDC00 && in[i+1]<0xE000) { c=0x10000+((c-0xD800)<<10)+(in[i+1]-0xDC00); ++i; }
        if (c<0x80) out[n++]=(char)c;
        else if (c<0x800) { out[n++]=(char)(0xC0|c>>6); out[n++]=(char)(0x80|(c&63)); }
        else if (c<0x10000) { out[n++]=(char)(0xE0|c>>12); out[n++]=(char)(0x80|((c>>6)&63)); out[n++]=(char)(0x80|(c&63)); }
        else { out[n++]=(char)(0xF0|c>>18); out[n++]=(char)(0x80|((c>>12)&63)); out[n++]=(char)(0x80|((c>>6)&63)); out[n++]=(char)(0x80|(c&63)); }
    }
    out[n]=0; return n;
}
static void utf8_to_utf16(const char *in, uint16_t *out, uint32_t max) {
    uint32_t n=0;
    for (const unsigned char *p=(const unsigned char *)in; *p && n<max;) {
        uint32_t c; int extra;
        if (*p<0x80) { c=*p; extra=0; } else if ((*p&0xE0)==0xC0) { c=*p&31; extra=1; }
        else if ((*p&0xF0)==0xE0) { c=*p&15; extra=2; } else { c=*p&7; extra=3; }
        ++p;
        for (int k=0;k<extra && (*p&0xC0)==0x80;++k) c=(c<<6)|(*p++&63);
        if (c>=0x10000) { if (n+2>max) break; c-=0x10000; out[n++]=(uint16_t)(0xD800+(c>>10)); out[n++]=(uint16_t)(0xDC00+(c&1023)); }
        else out[n++]=(uint16_t)c;
    }
    out[n<max ? n : max]=0;
}
static void ime_complete(int end_status, const char *text) {
    if (!end_status && ime.buffer && ime.max_length) utf8_to_utf16(text,ime.buffer,ime.max_length);
    ime.end_status=end_status; ime.finished=1; ime.running=0;
    printf("Runtime: ImeDialog %s%s%s\n",end_status ? "cancelled" : "text: ",end_status ? "" : text,"");
}
MOD_DEF int32_t ime_init(const ImeParam *param, const void *extended) {
    (void)extended;
    if (!param || !param->buffer || !param->max_length) return (int32_t)0x80BC0004; /* IME INVALID_ADDRESS */
    if (ime.running) return (int32_t)0x80BC0003;                                  /* BUSY */
    runtime_profile_yield();
    memset(&ime,0,sizeof(ime));
    ime.buffer=param->buffer; ime.max_length=param->max_length; ime.running=1;
    char initial[512], prompt[256];
    utf16_to_utf8(param->buffer,param->max_length,initial,sizeof(initial));
    utf16_to_utf8(param->title,128,prompt,sizeof(prompt));
    const char *preset=getenv("SANCTUARY_IME_TEXT");
    if (preset) { ime_complete(0,preset); return 0; }
    /* An empty field starts with the user name: a controller alone can accept it (the port
     * has no on-screen keyboard). */
    char name[RUNTIME_PROFILE_NAME_SIZE];
    runtime_profile_name(param->user>=USER_ID && param->user<=MAX_USER_ID ? param->user : USER_ID,name);
    const char *start=initial[0] ? initial : name;
    if (!sanctuarygpu_text_input_begin(start,prompt[0] ? prompt : "Text")) ime_complete(0,start);
    else printf("Runtime: ImeDialog opened: shown on screen; keyboard Enter or Cross accepts, Esc or Circle cancels\n");
    return 0;
}
MOD_DEF int32_t ime_status(void) {
    if (ime.running) {
        char text[512];
        int state=sanctuarygpu_text_input_poll(text,sizeof(text));
        if (state) ime_complete(state==1 ? 0 : 1,text);
    }
    return ime.running ? 1 : ime.finished ? 2 : 0; /* Running / Finished / None */
}
MOD_DEF int32_t ime_result(uint32_t *result) {
    if (!ime.finished) return (int32_t)0x80BC0101; /* DIALOG NOT_FINISHED */
    if (result) *result=(uint32_t)ime.end_status;
    return 0;
}
MOD_DEF int32_t ime_term(void) { memset(&ime,0,sizeof(ime)); return 0; }
int runtime_dialog_busy(void) { return save_dialog.choosing || ime.running; }

/* ---- Trophies: unlocks are kept in <user>/trophies.txt ("id unix-time" per line; older files
 * have the id alone) and shown on screen.
 * The names come from the port's list (SANCTUARY_TROPHY_LIST: run.py writes out/trophies.tsv from
 * assets/trophies/<game>.json, "id<TAB>tier<TAB>group<TAB>name" per line): the game's own texts
 * (TROPCONF.ESFM) need Sony's trophy key. As on a PS4, the platinum comes by itself once every
 * other trophy of its group is unlocked. ---- */
static uint32_t trophy_flags[4]; /* SceNpTrophyFlagArray: trophy n is bit n%32 of word n/32 */
static int trophies_loaded, trophy_count;
static char trophy_path[1024];
static struct { char name[96]; char tier; int group; } trophy_list[128]; /* tier 0: not listed */
/* Reads the unlocks and counts the trophies (one TROPnnn.PNG icon each in trophy00.trp); lock held. */
static void trophies_load(void) {
    if (trophies_loaded) return;
    trophies_loaded=1;
    snprintf(trophy_path,sizeof(trophy_path),"%s/trophies.txt",runtime_file_user_dir());
    FILE *file=fopen(trophy_path,"r");
    char row[64];
    for (int id; file && fgets(row,sizeof(row),file);)
        if (sscanf(row,"%d",&id)==1 && id>=0 && id<128) trophy_flags[id/32]|=1u<<id%32;
    if (file) fclose(file);
    const char *list=getenv("SANCTUARY_TROPHY_LIST");
    FILE *names=list && *list ? fopen(list,"r") : NULL;
    char line[512];
    while (names && fgets(line,sizeof(line),names)) {
        int id, group; char tier[16], name[sizeof(trophy_list[0].name)];
        line[strcspn(line,"\r\n")]=0;
        if (sscanf(line,"%d\t%15[^\t]\t%d\t%95[^\t]",&id,tier,&group,name)!=4 || id<0 || id>=128) continue;
        snprintf(trophy_list[id].name,sizeof(trophy_list[id].name),"%s",name);
        trophy_list[id].tier=tier[0]; trophy_list[id].group=group; /* p g s b */
    }
    if (names) fclose(names);
    static unsigned char trp[0x60+256*64];
    const int fd=(int)runtime_file_open("/app0/sce_sys/trophy/trophy00.trp",0,0);
    if (fd<0) return;
    const int64_t size=runtime_file_read(fd,trp,sizeof(trp));
    runtime_file_close(fd);
    const uint32_t entries=(uint32_t)trp[0x10]<<24|trp[0x11]<<16|trp[0x12]<<8|trp[0x13];
    for (uint32_t i=0; i<entries && 0x60+(i+1)*64<=(uint64_t)(size>0 ? size : 0); ++i) {
        const char *name=(const char *)trp+0x60+i*64;
        if (!strncmp(name,"TROP",4) && !strncmp(name+7,".PNG",5)) ++trophy_count;
    }
}

MOD_DEF int32_t trophy_unlock(int32_t ctx,int32_t handle,int32_t id,int32_t *platinum);
/* Development aid: SANCTUARY_TROPHY_TEST="id,id..." unlocks those trophies 20 s after the game opens
 * its trophies, to see the notices without playing up to them (they are recorded like real ones). */
static void *trophy_test(void *arg) {
    (void)arg;
#if defined(SANC_NATIVE_SERVICES) && defined(_WIN32)
    compat_sleep_ns(UINT64_C(20000000000));
#else
    struct timespec wait={20,0}; nanosleep(&wait,NULL);
#endif
    const char *list=getenv("SANCTUARY_TROPHY_TEST");
    for (char *end; list && *list; list=*end ? end+1 : end) {
        const long id=strtol(list,&end,10);
        if (end==list) break;
        int32_t platinum;
        trophy_unlock(0,0,(int32_t)id,&platinum);
    }
    return NULL;
}
MOD_DEF int32_t trophy_context(int32_t *ctx,int32_t user,uint32_t label,uint64_t options) {
    (void)user; (void)label; (void)options;
    if (!ctx) return TROPHY_INVALID;
    *ctx=new_id();
    printf("Runtime: trophy context %d created\n",*ctx);
    static int testing;
#if defined(SANC_NATIVE_SERVICES) && defined(_WIN32)
    if (!testing++ && getenv("SANCTUARY_TROPHY_TEST")) sanc_media_start_detached(trophy_test,NULL);
#else
    pthread_t thread;
    if (!testing++ && getenv("SANCTUARY_TROPHY_TEST") && !pthread_create(&thread,NULL,trophy_test,NULL)) pthread_detach(thread);
#endif
    return 0;
}
MOD_DEF int32_t trophy_handle(int32_t *handle) { if (!handle) return TROPHY_INVALID; *handle=new_id(); return 0; }
MOD_DEF int32_t trophy_register(int32_t ctx,int32_t handle,uint64_t options) { (void)ctx; (void)handle; (void)options; return 0; }
static int trophy_has(int id) { return (trophy_flags[id/32]>>id%32)&1; }
/* Records an unlock; lock held. */
static void trophy_record(int id) {
    trophy_flags[id/32]|=1u<<id%32;
    FILE *file=fopen(trophy_path,"a");
    /* The unlock time (Unix seconds) after the id: trophy trackers show it (GitHub #3). */
    if (file) { fprintf(file,"%d %lld\n",id,(long long)time(NULL)); fclose(file); }
}
/* The platinum of id's group when id completed it (every other listed trophy of the group is
 * unlocked and the platinum is not yet), else -1; lock held. */
static int trophy_platinum_earned(int id) {
    if (!trophy_list[id].tier) return -1;
    int platinum=-1;
    for (int i=0; i<128; ++i) {
        if (!trophy_list[i].tier || trophy_list[i].group!=trophy_list[id].group) continue;
        if (trophy_list[i].tier=='p') platinum=i;
        else if (!trophy_has(i)) return -1;
    }
    return platinum>=0 && !trophy_has(platinum) ? platinum : -1;
}
/* "Trophy unlocked · Bronze" and the name on the next line, in the game's language (English names:
 * the list has the PS4's English texts). */
static void trophy_notice(int id) {
    static const struct { int lang; const char *head, *tiers[4]; } words[]={
        {17,"Troféu desbloqueado",{"Platina","Ouro","Prata","Bronze"}},
        {7,"Troféu desbloqueado",{"Platina","Ouro","Prata","Bronze"}},
        {3,"Trofeo desbloqueado",{"Platino","Oro","Plata","Bronce"}},
        {20,"Trofeo desbloqueado",{"Platino","Oro","Plata","Bronce"}},
        {2,"Trophée débloqué",{"Platine","Or","Argent","Bronze"}},
        {4,"Trophäe freigeschaltet",{"Platin","Gold","Silber","Bronze"}},
        {5,"Trofeo sbloccato",{"Platino","Oro","Argento","Bronzo"}},
        {16,"Trofeum odblokowane",{"Platyna","Złoto","Srebro","Brąz"}},
        {8,"Трофей получен",{"Платина","Золото","Серебро","Бронза"}},
    };
    const char *head="Trophy unlocked", *tiers[4]={"Platinum","Gold","Silver","Bronze"};
    for (size_t i=0; i<sizeof(words)/sizeof(words[0]); ++i)
        if (words[i].lang==language()) {
            head=words[i].head;
            for (size_t j=0; j<sizeof(tiers)/sizeof(tiers[0]); ++j) tiers[j]=words[i].tiers[j];
        }
    const char *tier=NULL;
    switch (trophy_list[id].tier) {
    case 'p': tier=tiers[0]; break; case 'g': tier=tiers[1]; break;
    case 's': tier=tiers[2]; break; case 'b': tier=tiers[3]; break;
    }
    char text[256];
    if (trophy_list[id].name[0]) snprintf(text,sizeof(text),"%s · %s\n%s",head,tier ? tier : "?",trophy_list[id].name);
    else snprintf(text,sizeof(text),"%s (%d)",head,id);
    sanctuarygpu_notice(text);
}
MOD_DEF int32_t trophy_unlock(int32_t ctx,int32_t handle,int32_t id,int32_t *platinum) {
    (void)ctx; (void)handle;
    if (platinum) *platinum=-1;
    if (id<0 || id>=128) return TROPHY_INVALID_ID;
    pthread_mutex_lock(&lock);
    trophies_load();
    const int unlocked=trophy_has(id);
    int earned=-1;
    if (!unlocked) {
        trophy_record(id);
        earned=trophy_platinum_earned(id);
        if (earned>=0) trophy_record(earned);
    }
    pthread_mutex_unlock(&lock);
    if (unlocked) return TROPHY_ALREADY_UNLOCKED;
    printf("Runtime: trophy %d unlocked%s%s\n",id,trophy_list[id].name[0] ? ": " : "",trophy_list[id].name);
    trophy_notice(id);
    if (earned>=0) {
        printf("Runtime: trophy %d unlocked (platinum)\n",earned);
        trophy_notice(earned);
        if (platinum) *platinum=earned;
    }
    return 0;
}
MOD_DEF int32_t trophy_game_info(int32_t ctx,int32_t handle,void *details,void *data) {
    (void)ctx; (void)handle;
    if (details) { uint64_t size; memcpy(&size,details,8); memset((char *)details+8,0,size>8 && size<4096 ? size-8 : 0); }
    if (data) { uint64_t size; memcpy(&size,data,8); memset((char *)data+8,0,size>8 && size<4096 ? size-8 : 0); }
    return 0;
}
MOD_DEF int32_t trophy_info(int32_t ctx,int32_t handle,int32_t id,void *details,void *data) {
    (void)id; return trophy_game_info(ctx,handle,details,data);
}
/* The saved unlocks; count is the number of trophies in the game. */
MOD_DEF int32_t trophy_unlock_state(int32_t ctx,int32_t handle,uint32_t *flags,uint32_t *count) {
    if (!flags || !count) return TROPHY_INVALID;
    if (ctx<=0 || handle<=0) return TROPHY_INVALID;
    pthread_mutex_lock(&lock);
    trophies_load();
    memcpy(flags,trophy_flags,16); *count=(uint32_t)trophy_count;
    static int told;
    int listed=0, unlocked=0;
    for (int i=0; i<128; ++i) { listed+=trophy_list[i].tier!=0; unlocked+=trophy_has(i); }
    pthread_mutex_unlock(&lock);
    if (!told++) printf("Runtime: trophies: %d in the game, %d named, %d unlocked\n",trophy_count,listed,unlocked);
    return 0;
}
MOD_DEF int32_t trophy_release(int32_t id) { return id>0 ? 0 : TROPHY_INVALID; }

/* ---- PlayGo: fully installed package ---- */
static int playgo_handle, playgo_chunks=-1;
/* Language mask: language n is bit 63-n; it starts as the system language. */
static uint64_t playgo_languages;
MOD_DEF int32_t playgo_init(const void *params) {
    (void)params;
    playgo_languages=language()>=0 && language()<48 ? UINT64_C(1)<<(63-language()) : 0;
    int fd=(int)runtime_file_open("/app0/sce_sys/playgo-chunk.dat",0,0);
    unsigned char header[12];
    playgo_chunks=1;
    if (fd>=0) {
        if (runtime_file_read(fd,header,sizeof(header))==sizeof(header)) playgo_chunks=header[10]|header[11]<<8;
        runtime_file_close(fd);
    }
    printf("Runtime: PlayGo initialized; %d chunks, all installed locally\n",playgo_chunks);
    return 0;
}
MOD_DEF int32_t playgo_open(int32_t *handle,const void *param) {
    (void)param;
    if (!handle) return PLAYGO_BAD_POINTER;
    playgo_handle=1; *handle=1; return 0;
}
MOD_DEF int32_t playgo_chunk_ids(int32_t handle,uint16_t *ids,uint32_t count,uint32_t *out) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!out) return PLAYGO_BAD_POINTER;
    if (ids && !count) return PLAYGO_BAD_SIZE;
    if (!ids) { *out=(uint32_t)playgo_chunks; return 0; }
    uint32_t n=count<(uint32_t)playgo_chunks ? count : (uint32_t)playgo_chunks;
    for (uint32_t i=0;i<n;++i) ids[i]=(uint16_t)i;
    *out=n; return 0;
}
MOD_DEF int32_t playgo_locus(int32_t handle,const uint16_t *ids,uint32_t count,int8_t *loci) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!ids || !loci) return PLAYGO_BAD_POINTER;
    if (!count) return PLAYGO_BAD_SIZE;
    for (uint32_t i=0;i<count;++i) {
        if (ids[i]>=playgo_chunks) return PLAYGO_BAD_CHUNK;
        loci[i]=3; /* LocalFast */
    }
    return 0;
}
MOD_DEF int32_t playgo_speed(int32_t handle,int32_t speed) { (void)speed; return handle==playgo_handle && handle ? 0 : PLAYGO_BAD_HANDLE; }
MOD_DEF int32_t playgo_get_speed(int32_t handle,int32_t *speed) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!speed) return PLAYGO_BAD_POINTER;
    *speed=2; return 0; /* Full: nothing left to install */
}
/* Progress of installed chunks: done (1 of 1, never a zero total to divide by). */
MOD_DEF int32_t playgo_progress(int32_t handle,const uint16_t *ids,uint32_t count,uint64_t *out) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!ids || !out) return PLAYGO_BAD_POINTER;
    if (!count) return PLAYGO_BAD_SIZE;
    for (uint32_t i=0;i<count;++i) if (ids[i]>=playgo_chunks) return PLAYGO_BAD_CHUNK;
    out[0]=out[1]=1; return 0;
}
MOD_DEF int32_t playgo_todo(int32_t handle,const void *list,uint32_t count) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!list) return PLAYGO_BAD_POINTER;
    return count ? 0 : PLAYGO_BAD_SIZE; /* everything is installed: nothing to schedule */
}
MOD_DEF int32_t playgo_close(int32_t handle) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    playgo_handle=0; return 0;
}
MOD_DEF int32_t playgo_terminate(void) { playgo_handle=0; return 0; }
MOD_DEF int32_t playgo_get_languages(int32_t handle,uint64_t *mask) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    if (!mask) return PLAYGO_BAD_POINTER;
    *mask=playgo_languages; return 0;
}
MOD_DEF int32_t playgo_set_languages(int32_t handle,uint64_t mask) {
    if (handle!=playgo_handle || !handle) return PLAYGO_BAD_HANDLE;
    playgo_languages=mask; return 0;
}

/* ---- DiscMap: the game is fully installed, no disc bitmap exists ---- */
#define DISC_MAP_NO_BITMAP ((int32_t)0x81100004)
MOD_DEF int32_t discmap_on_hdd(const char *path,int64_t offset,int64_t size,int32_t *result) {
    (void)path; (void)offset; (void)size; (void)result; return DISC_MAP_NO_BITMAP;
}
MOD_DEF int32_t discmap_8a82(const char *path,int64_t offset,int64_t size,int32_t *flags,int32_t *r1,int32_t *r2) {
    (void)path; (void)offset; (void)size; (void)flags; (void)r1; (void)r2; return DISC_MAP_NO_BITMAP;
}

/* ---- Devices that are absent: mouse, microphone, voice chat ---- */
/* A mouse port opens but never reports a connected device. */
MOD_DEF int32_t mouse_open(int32_t user,int32_t type,int32_t index,const void *param) { (void)user; (void)type; (void)index; (void)param; return new_id(); }
MOD_DEF int32_t mouse_read(int32_t handle,unsigned char *data,int32_t count) {
    (void)handle;
    if (!data || count<1) return (int32_t)0x80DF0001;
    memset(data,0,40); return 1; /* timestamp 0, connected=false */
}
MOD_DEF int32_t mouse_close(int32_t handle) { (void)handle; return 0; }
MOD_DEF int32_t audio_in_open(void) { return AUDIO_IN_NOT_OPENED; }


/* ---- Diablo III (CUSA00242): offline answers for the remaining PSN/network imports ---- */
/* No party service: initialisation succeeds, no party ever exists. */
MOD_DEF int32_t party_ok(void) { return 0; }
/* Common dialogs that need PSN report "not available"; nothing is ever shown. */
#define COMMON_DIALOG_NOT_SUPPORTED ((int32_t)0x80B80004)
MOD_DEF int32_t dialog_unavailable(void) { return COMMON_DIALOG_NOT_SUPPORTED; }
/* sceNetCtlGetResult(eventType, int *errorCode): the last connection attempt failed (no network). */
MOD_DEF int32_t netctl_result(int32_t event,int32_t *error) { (void)event; if (error) *error=(int32_t)0x80412102; return 0; }
/* Voice chat has no ports: attribute queries fail, settings are accepted. */
MOD_DEF int32_t voice_no_port(void) { return (int32_t)0x8082000A; }

/* sceNetGetMemoryPoolStats / sceSslGetMemoryPoolStats(ctx, stats): an empty, unused pool. */
MOD_DEF int32_t pool_stats(int32_t ctx,void *stats) { (void)ctx; if (stats) memset(stats,0,24); return 0; }

static const RuntimeExport exports[]={
    /* Diablo III 1.47 (CUSA00243 update): the account-id ("A") and newer variants */
    {"sceNpPartyRegisterHandlerA",MOD_ENTRY(party_ok)}, {"sceNpGetParentalControlInfoA",MOD_ENTRY(np_signed_out)},
    {"sceHttpCreateRequestWithURL2",MOD_ENTRY(http_object)}, {"sceHttpParseResponseHeader",MOD_ENTRY(http_fail)},
    {"sceNetGetMemoryPoolStats",MOD_ENTRY(pool_stats)}, {"sceSslGetMemoryPoolStats",MOD_ENTRY(pool_stats)},
    {"sceScreenShotSetParam",MOD_ENTRY(ok_void)}, {"scePthreadCancel",MOD_ENTRY(ok_void)},
    /* Diablo III offline set */
    {"sceNpPartyInitialize",MOD_ENTRY(party_ok)}, {"sceNpPartyTerminate",MOD_ENTRY(party_ok)},
    {"sceNpPartyRegisterHandler",MOD_ENTRY(party_ok)}, {"sceNpPartyCheckCallback",MOD_ENTRY(party_ok)},
    {"sceGameCustomDataDialogOpen",MOD_ENTRY(dialog_unavailable)}, {"sceGameCustomDataDialogGetResult",MOD_ENTRY(dialog_unavailable)},
    {"sceInvitationDialogOpen",MOD_ENTRY(dialog_unavailable)}, {"sceInvitationDialogGetResult",MOD_ENTRY(dialog_unavailable)},
    {"sceHttpCreateConnection",MOD_ENTRY(http_object)}, {"sceHttpCreateRequest2",MOD_ENTRY(http_object)},
    {"sceHttpRemoveRequestHeader",MOD_ENTRY(ok_void)}, {"sceNetResolverAbort",MOD_ENTRY(ok_void)},
    {"sceNetCtlGetResult",MOD_ENTRY(netctl_result)},
    {"sceNpGetAccountCountry",MOD_ENTRY(np_signed_out)}, {"sceNpInGameMessagePrepare",MOD_ENTRY(np_signed_out)},
    {"sceNpInGameMessageSendData",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetUserInfoList",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SignalingGetConnectionInfo",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetFriendsRanking",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetFriendsRankingAsync",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByNpId",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetData",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetDataVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetMultiSlotVariableVUser",MOD_ENTRY(np_signed_out)}, {"sceNpTusSetData",MOD_ENTRY(np_signed_out)},
    {"sceNpTusSetDataVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpLookupCreateRequest",MOD_ENTRY(np_request_ctx)}, {"sceNpWordFilterCreateTitleCtx",MOD_ENTRY(np_request)},
    {"sceNpWordFilterCreateAsyncRequest",MOD_ENTRY(np_request_ctx)}, {"sceNpWordFilterCensorComment",MOD_ENTRY(np_signed_out)},
    {"sceNpWordFilterPollAsync",MOD_ENTRY(np_poll)},
    {"sceNpWebApiCreateServicePushEventFilter",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiDeleteServicePushEventFilter",MOD_ENTRY(ok_void)},
    {"sceNpWebApiRegisterServicePushEventCallback",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiUnregisterServicePushEventCallback",MOD_ENTRY(ok_void)},
    {"sceSystemServiceShowDisplaySafeAreaSettings",MOD_ENTRY(ok_void)},
    {"sceVoiceGetPortAttr",MOD_ENTRY(voice_no_port)}, {"sceVoiceSetMuteFlag",MOD_ENTRY(ok_void)}, {"sceVoiceSetVolume",MOD_ENTRY(ok_void)},
    {"sceUserServiceInitialize",MOD_ENTRY(user_initialize)}, {"sceUserServiceTerminate",MOD_ENTRY(user_terminate)},
    {"sceUserServiceGetInitialUser",MOD_ENTRY(user_initial)}, {"sceUserServiceGetLoginUserIdList",MOD_ENTRY(user_list)},
    {"sceUserServiceGetUserName",MOD_ENTRY(user_name)}, {"sceUserServiceGetEvent",MOD_ENTRY(user_event)},
    {"sceSystemServiceParamGetInt",MOD_ENTRY(system_param)}, {"sceSystemServiceGetStatus",MOD_ENTRY(system_status)},
    {"sceSystemServiceReceiveEvent",MOD_ENTRY(system_event)}, {"sceSystemServiceHideSplashScreen",MOD_ENTRY(hide_splash)},
    {"sceSystemServiceLaunchWebBrowser",MOD_ENTRY(launch_browser)},
    {"sceSystemServiceGetDisplaySafeAreaInfo",MOD_ENTRY(safe_area)}, {"sceSystemServiceDisableMusicPlayer",MOD_ENTRY(disable_music_player)},
    {"sceNetInit",MOD_ENTRY(net_init)}, {"sceNetTerm",MOD_ENTRY(net_term)}, {"sceNetErrnoLoc",MOD_ENTRY(net_errno_loc)},
    {"sceNetPoolCreate",MOD_ENTRY(net_pool_create)}, {"sceNetPoolDestroy",MOD_ENTRY(net_pool_destroy)},
    {"sceNetEpollCreate",MOD_ENTRY(net_epoll_create)}, {"sceNetEpollDestroy",MOD_ENTRY(net_epoll_destroy)},
    {"sceNetResolverCreate",MOD_ENTRY(net_resolver_create)}, {"sceNetResolverDestroy",MOD_ENTRY(net_resolver_destroy)},
    {"sceNetHtons",MOD_ENTRY(net_htons)}, {"sceNetNtohs",MOD_ENTRY(net_ntohs)}, {"sceNetHtonl",MOD_ENTRY(net_htonl)}, {"sceNetNtohl",MOD_ENTRY(net_ntohl)},
    {"sceNetInetPton",MOD_ENTRY(net_pton)}, {"sceNetInetNtop",MOD_ENTRY(net_ntop)},
    {"sceNetSocket",MOD_ENTRY(net_unreachable)}, {"sceNetConnect",MOD_ENTRY(net_unreachable)}, {"sceNetBind",MOD_ENTRY(net_unreachable)},
    {"sceNetListen",MOD_ENTRY(net_unreachable)}, {"sceNetAccept",MOD_ENTRY(net_unreachable)}, {"sceNetSend",MOD_ENTRY(net_unreachable)},
    {"sceNetSendto",MOD_ENTRY(net_unreachable)}, {"sceNetRecv",MOD_ENTRY(net_unreachable)}, {"sceNetRecvfrom",MOD_ENTRY(net_unreachable)},
    {"sceNetSetsockopt",MOD_ENTRY(net_unreachable)}, {"sceNetGetsockopt",MOD_ENTRY(net_unreachable)},
    {"sceNetGetsockname",MOD_ENTRY(net_unreachable)}, {"sceNetShutdown",MOD_ENTRY(net_unreachable)},
    {"sceNetSocketClose",MOD_ENTRY(net_unreachable)}, {"sceNetSocketAbort",MOD_ENTRY(net_unreachable)},
    {"sceNetEpollControl",MOD_ENTRY(net_unreachable)}, {"sceNetEpollWait",MOD_ENTRY(net_unreachable)}, {"sceNetEpollAbort",MOD_ENTRY(net_unreachable)},
    {"sceNetResolverStartNtoa",MOD_ENTRY(net_unreachable)}, {"sceNetResolverStartAton",MOD_ENTRY(net_unreachable)},
    {"sceNetCtlGetState",MOD_ENTRY(netctl_state)}, {"sceNetCtlGetInfo",MOD_ENTRY(netctl_info)},
    {"sceNetCtlRegisterCallback",MOD_ENTRY(netctl_register)}, {"sceNetCtlCheckCallback",MOD_ENTRY(netctl_check)},
    {"sceNetCtlUnregisterCallback",MOD_ENTRY(netctl_unregister)}, {"sceNetCtlGetNatInfo",MOD_ENTRY(netctl_nat)},
    {"sceSslInit",MOD_ENTRY(lib_init_id)}, {"sceSslTerm",MOD_ENTRY(ok_void)},
    {"sceHttpInit",MOD_ENTRY(lib_init_id)}, {"sceHttpTerm",MOD_ENTRY(ok_void)},
    {"sceHttpCreateTemplate",MOD_ENTRY(http_object)}, {"sceHttpDeleteTemplate",MOD_ENTRY(ok_void)},
    {"sceHttpCreateConnectionWithURL",MOD_ENTRY(http_object)}, {"sceHttpCreateRequestWithURL",MOD_ENTRY(http_object)},
    {"sceHttpSendRequest",MOD_ENTRY(http_fail)}, {"sceHttpCreateEpoll",MOD_ENTRY(http_epoll)},
    {"sceHttpSetNonblock",MOD_ENTRY(ok_void)}, {"sceHttpSetConnectTimeOut",MOD_ENTRY(ok_void)},
    {"sceHttpsEnableOption",MOD_ENTRY(ok_void)}, {"sceHttpsDisableOption",MOD_ENTRY(ok_void)},
    {"sceHttpAddRequestHeader",MOD_ENTRY(ok_void)}, {"sceHttpSetRequestContentLength",MOD_ENTRY(ok_void)},
    {"sceHttpDeleteConnection",MOD_ENTRY(ok_void)}, {"sceHttpDeleteRequest",MOD_ENTRY(ok_void)},
    {"sceHttpAbortWaitRequest",MOD_ENTRY(ok_void)}, {"sceHttpDestroyEpoll",MOD_ENTRY(ok_void)},
    {"sceHttpSetEpoll",MOD_ENTRY(ok_void)}, {"sceHttpUnsetEpoll",MOD_ENTRY(ok_void)}, {"sceHttpWaitRequest",MOD_ENTRY(http_wait)},
    {"sceHttpGetStatusCode",MOD_ENTRY(http_fail)}, {"sceHttpGetResponseContentLength",MOD_ENTRY(http_fail)},
    {"sceHttpReadData",MOD_ENTRY(http_fail)},
    {"sceNpGetState",MOD_ENTRY(np_state)}, {"sceNpGetOnlineId",MOD_ENTRY(np_signed_out)}, {"sceNpGetNpId",MOD_ENTRY(np_signed_out)},
    {"sceNpRegisterStateCallback",MOD_ENTRY(np_register)}, {"sceNpUnregisterStateCallback",MOD_ENTRY(ok_void)},
    {"sceNpRegisterGamePresenceCallback",MOD_ENTRY(np_register_void)}, {"sceNpRegisterPlusEventCallback",MOD_ENTRY(np_register)},
    {"sceNpUnregisterPlusEventCallback",MOD_ENTRY(ok_void)}, {"sceNpCheckCallback",MOD_ENTRY(ok_void)},
    {"sceNpSetNpTitleId",MOD_ENTRY(ok_void)}, {"sceNpNotifyPlusFeature",MOD_ENTRY(ok_void)}, {"sceNpSetContentRestriction",MOD_ENTRY(ok_void)},
    {"sceNpCreateAsyncRequest",MOD_ENTRY(np_request)}, {"sceNpDeleteRequest",MOD_ENTRY(ok_void)}, {"sceNpAbortRequest",MOD_ENTRY(ok_void)},
    {"sceNpPollAsync",MOD_ENTRY(np_poll)}, {"sceNpCheckNpAvailability",MOD_ENTRY(np_signed_out)},
    {"sceNpGetParentalControlInfo",MOD_ENTRY(np_signed_out)}, {"sceNpCheckPlus",MOD_ENTRY(np_signed_out)},
    {"sceNpGetGamePresenceStatus",MOD_ENTRY(np_signed_out)},
    {"sceNpCmpNpId",MOD_ENTRY(np_compare)}, {"sceNpCmpOnlineId",MOD_ENTRY(np_compare)},
    {"sceNpAuthCreateAsyncRequest",MOD_ENTRY(np_request)}, {"sceNpAuthDeleteRequest",MOD_ENTRY(ok_void)},
    {"sceNpAuthPollAsync",MOD_ENTRY(np_poll)}, {"sceNpAuthGetAuthorizationCode",MOD_ENTRY(np_signed_out)},
    {"sceNpLookupCreateTitleCtx",MOD_ENTRY(np_request)}, {"sceNpLookupDeleteTitleCtx",MOD_ENTRY(ok_void)},
    {"sceNpLookupCreateAsyncRequest",MOD_ENTRY(np_request_ctx)}, {"sceNpLookupDeleteRequest",MOD_ENTRY(ok_void)},
    {"sceNpLookupAbortRequest",MOD_ENTRY(ok_void)}, {"sceNpLookupPollAsync",MOD_ENTRY(np_poll)}, {"sceNpLookupNpId",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreCreateNpTitleCtx",MOD_ENTRY(np_request_ctx)}, {"sceNpScoreDeleteNpTitleCtx",MOD_ENTRY(ok_void)},
    {"sceNpScoreCreateRequest",MOD_ENTRY(np_request)}, {"sceNpScoreDeleteRequest",MOD_ENTRY(ok_void)}, {"sceNpScoreAbortRequest",MOD_ENTRY(ok_void)},
    {"sceNpWebApiInitialize",MOD_ENTRY(lib_init_id)}, {"sceNpWebApiTerminate",MOD_ENTRY(ok_void)},
    {"sceNpWebApiCreateContext",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiCreateRequest",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiSendRequest",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiDeleteRequest",MOD_ENTRY(ok_void)}, {"sceNpWebApiAbortRequest",MOD_ENTRY(ok_void)},
    {"sceNpWebApiDeleteContext",MOD_ENTRY(ok_void)}, {"sceNpWebApiReadData",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiGetHttpStatusCode",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiGetHttpResponseHeaderValue",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiGetHttpResponseHeaderValueLength",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiCreatePushEventFilter",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiDeletePushEventFilter",MOD_ENTRY(ok_void)},
    {"sceNpWebApiRegisterPushEventCallback",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiUnregisterPushEventCallback",MOD_ENTRY(ok_void)},
    {"sceNpWebApiUtilityParseNpId",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2ContextStart",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2ContextStop",MOD_ENTRY(ok_void)},
    {"sceNpMatching2DestroyContext",MOD_ENTRY(ok_void)},
    {"sceNpMatching2RegisterContextCallback",MOD_ENTRY(ok_void)}, {"sceNpMatching2RegisterLobbyEventCallback",MOD_ENTRY(ok_void)},
    {"sceNpMatching2RegisterRoomEventCallback",MOD_ENTRY(ok_void)}, {"sceNpMatching2RegisterSignalingCallback",MOD_ENTRY(ok_void)},
    {"sceNpMatching2SetDefaultRequestOptParam",MOD_ENTRY(ok_void)},
    {"sceNpMatching2CreateJoinRoom",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2JoinRoom",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2LeaveRoom",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SearchRoom",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetServerId",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GetWorldInfoList",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetLobbyInfoList",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2JoinLobby",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2LeaveLobby",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GrantRoomOwner",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2KickoutRoomMember",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SetRoomDataExternal",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2SetRoomDataInternal",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SetRoomMemberDataInternal",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2SignalingGetConnectionStatus",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SignalingGetPingInfo",MOD_ENTRY(np_signed_out)},
    {"sceNpSignalingDeleteContext",MOD_ENTRY(ok_void)}, {"sceNpSignalingActivateConnection",MOD_ENTRY(np_signed_out)},
    {"sceNpSignalingDeactivateConnection",MOD_ENTRY(ok_void)}, {"sceNpSignalingGetConnectionStatus",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreCensorComment",MOD_ENTRY(np_signed_out)}, {"sceNpScoreSanitizeComment",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetBoardInfo",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetGameData",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByNpIdPcId",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetRankingByRange",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreRecordGameData",MOD_ENTRY(np_signed_out)}, {"sceNpScoreRecordScore",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreSetPlayerCharacterId",MOD_ENTRY(ok_void)},
    {"sceVoiceCreatePort",MOD_ENTRY(voice_port)}, {"sceVoiceDeletePort",MOD_ENTRY(ok_void)},
    {"sceVoiceConnectIPortToOPort",MOD_ENTRY(ok_void)}, {"sceVoiceDisconnectIPortFromOPort",MOD_ENTRY(ok_void)},
    {"sceVoiceStart",MOD_ENTRY(ok_void)}, {"sceVoiceStop",MOD_ENTRY(ok_void)}, {"sceVoiceGetPortInfo",MOD_ENTRY(voice_info)},
    {"sceVoiceReadFromOPort",MOD_ENTRY(voice_read)}, {"sceVoiceWriteToIPort",MOD_ENTRY(voice_write)},
    {"sceAudioInInput",MOD_ENTRY(audio_in_open)}, {"sceAudioInClose",MOD_ENTRY(audio_in_open)},
    {"sceNpMatching2Initialize",MOD_ENTRY(ok_void)}, {"sceNpMatching2Terminate",MOD_ENTRY(ok_void)},
    {"sceNpMatching2CreateContext",MOD_ENTRY(np_signed_out)},
    /* WipEout (NpToolkit2): the toolkit's callback hooks and the account-id ("A") variants
     * answer like the calls above: offline, signed out. */
    {"sceNetCtlRegisterCallbackForNpToolkit",MOD_ENTRY(netctl_register)}, {"sceNetCtlUnregisterCallbackForNpToolkit",MOD_ENTRY(netctl_unregister)},
    {"sceNetCtlCheckCallbackForNpToolkit",MOD_ENTRY(netctl_check)},
    {"sceNpRegisterStateCallbackForToolkit",MOD_ENTRY(ok_void)}, {"sceNpUnregisterStateCallbackForToolkit",MOD_ENTRY(ok_void)},
    {"sceNpCheckCallbackForLib",MOD_ENTRY(ok_void)},
    {"sceUserServiceRegisterEventCallback",MOD_ENTRY(user_register_callback)},
    {"sceUserServiceUnregisterEventCallback",MOD_ENTRY(user_unregister_callback)},
    {"sceNpGetAccountIdA",MOD_ENTRY(np_signed_out)}, {"sceNpGetAccountCountryA",MOD_ENTRY(np_signed_out)},
    {"sceNpGetAccountLanguageA",MOD_ENTRY(np_signed_out)}, {"sceNpGetAccountDateOfBirthA",MOD_ENTRY(np_signed_out)},
    {"sceNpGetUserIdByAccountId",MOD_ENTRY(np_signed_out)}, {"sceNpCheckNpAvailabilityA",MOD_ENTRY(np_signed_out)},
    {"sceNpCheckNpReachability",MOD_ENTRY(np_signed_out)}, {"sceNpGetNpReachabilityState",MOD_ENTRY(np_signed_out)},
    {"sceNpCreateRequest",MOD_ENTRY(np_request)},
    {"sceNpInGameMessageInitialize",MOD_ENTRY(lib_init_id)}, {"sceNpInGameMessageTerminate",MOD_ENTRY(ok_void)},
    {"sceNpInGameMessageCreateHandle",MOD_ENTRY(np_request)}, {"sceNpInGameMessageDeleteHandle",MOD_ENTRY(ok_void)},
    {"sceNpInGameMessagePrepareA",MOD_ENTRY(np_signed_out)}, {"sceNpInGameMessageSendDataA",MOD_ENTRY(np_signed_out)},
    {"sceNpInGameMessageGetMemoryPoolStatistics",MOD_ENTRY(np_signed_out)},
    {"sceNpAuthCreateRequest",MOD_ENTRY(np_request)}, {"sceNpAuthAbortRequest",MOD_ENTRY(ok_void)},
    {"sceNpAuthGetAuthorizationCodeA",MOD_ENTRY(np_signed_out)}, {"sceNpAuthGetIdTokenA",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreCreateNpTitleCtxA",MOD_ENTRY(np_request_ctx)},
    {"sceNpScoreGetFriendsRankingA",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetFriendsRankingForCrossSave",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetGameDataByAccountId",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetRankingByAccountId",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByAccountIdForCrossSave",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetRankingByAccountIdPcId",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByAccountIdPcIdForCrossSave",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetRankingByRangeA",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByRangeForCrossSave",MOD_ENTRY(np_signed_out)},
    {"sceNpTusCreateNpTitleCtxA",MOD_ENTRY(np_request_ctx)}, {"sceNpTssCreateNpTitleCtxA",MOD_ENTRY(np_request_ctx)},
    {"sceNpTusDeleteNpTitleCtx",MOD_ENTRY(ok_void)}, {"sceNpTusCreateRequest",MOD_ENTRY(np_request)},
    {"sceNpTusDeleteRequest",MOD_ENTRY(ok_void)}, {"sceNpTusAbortRequest",MOD_ENTRY(ok_void)},
    {"sceNpTssGetData",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetDataA",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetDataAVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetDataForCrossSave",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetDataForCrossSaveVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusSetDataA",MOD_ENTRY(np_signed_out)}, {"sceNpTusSetDataAVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusAddAndGetVariableA",MOD_ENTRY(np_signed_out)}, {"sceNpTusAddAndGetVariableAVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusAddAndGetVariableForCrossSave",MOD_ENTRY(np_signed_out)}, {"sceNpTusAddAndGetVariableForCrossSaveVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetMultiSlotVariableA",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetMultiSlotVariableAVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetMultiSlotVariableForCrossSave",MOD_ENTRY(np_signed_out)}, {"sceNpTusGetMultiSlotVariableForCrossSaveVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusSetMultiSlotVariableA",MOD_ENTRY(np_signed_out)}, {"sceNpTusSetMultiSlotVariableVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpTusDeleteMultiSlotDataA",MOD_ENTRY(np_signed_out)}, {"sceNpTusDeleteMultiSlotDataVUser",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2CreateContextA",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2CreateJoinRoomA",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2JoinRoomA",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GetUserInfoListA",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetRoomDataExternalList",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GetRoomDataInternal",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetRoomMemberDataInternal",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GetRoomMemberIdListLocal",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2GetSignalingOptParamLocal",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SetSignalingOptParam",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2SetUserInfo",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SignalingGetConnectionInfoA",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2SendRoomChatMessage",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2SendRoomMessage",MOD_ENTRY(np_signed_out)},
    {"sceNpMatching2RegisterRoomMessageCallback",MOD_ENTRY(ok_void)},
    {"sceNpMatching2GetMemoryInfo",MOD_ENTRY(np_signed_out)}, {"sceNpMatching2GetSslMemoryInfo",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiCreateContextA",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiCreateHandle",MOD_ENTRY(np_request)},
    {"sceNpWebApiDeleteHandle",MOD_ENTRY(ok_void)}, {"sceNpWebApiSendRequest2",MOD_ENTRY(np_signed_out)},
    {"sceNpWebApiCreateExtdPushEventFilter",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiDeleteExtdPushEventFilter",MOD_ENTRY(ok_void)},
    {"sceNpWebApiRegisterExtdPushEventCallbackA",MOD_ENTRY(np_signed_out)}, {"sceNpWebApiUnregisterExtdPushEventCallback",MOD_ENTRY(ok_void)},
    {"sceNpWebApiGetMemoryPoolStats",MOD_ENTRY(np_signed_out)},
    {"sceNpWordFilterCreateTitleCtxA",MOD_ENTRY(np_request_ctx)}, {"sceNpWordFilterDeleteTitleCtx",MOD_ENTRY(ok_void)},
    {"sceNpWordFilterCreateRequest",MOD_ENTRY(np_request)}, {"sceNpWordFilterDeleteRequest",MOD_ENTRY(ok_void)},
    {"sceNpWordFilterAbortRequest",MOD_ENTRY(ok_void)}, {"sceNpWordFilterSanitizeComment",MOD_ENTRY(np_signed_out)},
    {"sceNpBandwidthTestInitStart",MOD_ENTRY(np_signed_out)}, {"sceNpBandwidthTestGetStatus",MOD_ENTRY(np_signed_out)},
    {"sceNpBandwidthTestAbort",MOD_ENTRY(ok_void)}, {"sceNpBandwidthTestShutdown",MOD_ENTRY(np_signed_out)},
    {"sceNpSnsFacebookCreateRequest",MOD_ENTRY(np_request)}, {"sceNpSnsFacebookDeleteRequest",MOD_ENTRY(ok_void)},
    {"sceNpSnsFacebookGetAccessToken",MOD_ENTRY(np_signed_out)},
    {"sceNpSignalingInitialize",MOD_ENTRY(ok_void)}, {"sceNpSignalingTerminate",MOD_ENTRY(ok_void)},
    {"sceNpSignalingCreateContext",MOD_ENTRY(np_signed_out)},
    {"sceCommonDialogInitialize",MOD_ENTRY(common_init)},
    {"sceMsgDialogInitialize",MOD_ENTRY(msg_init)}, {"sceMsgDialogOpen",MOD_ENTRY(msg_open)},
    {"sceMsgDialogUpdateStatus",MOD_ENTRY(msg_status)}, {"sceMsgDialogTerminate",MOD_ENTRY(msg_term)},
    {"sceMsgDialogClose",MOD_ENTRY(msg_close)}, {"sceMsgDialogProgressBarSetValue",MOD_ENTRY(msg_progress)},
    {"sceMsgDialogGetResult",MOD_ENTRY(msg_result)}, {"sceMsgDialogGetStatus",MOD_ENTRY(msg_status)},
    {"sceSaveDataDialogInitialize",MOD_ENTRY(save_init)}, {"sceSaveDataDialogOpen",MOD_ENTRY(save_open)},
    {"sceSaveDataDialogUpdateStatus",MOD_ENTRY(save_status)}, {"sceSaveDataDialogTerminate",MOD_ENTRY(save_term)},
    {"sceSaveDataDialogGetStatus",MOD_ENTRY(save_status)}, {"sceSaveDataDialogClose",MOD_ENTRY(save_close)},
    {"sceSaveDataDialogProgressBarSetValue",MOD_ENTRY(save_progress)}, {"sceSaveDataDialogGetResult",MOD_ENTRY(save_result)},
    {"sceSaveDataDialogIsReadyToDisplay",MOD_ENTRY(save_ready)},
    {"sceNpProfileDialogInitialize",profile_init}, {"sceNpProfileDialogOpen",profile_open},
    {"sceNpProfileDialogUpdateStatus",profile_status}, {"sceNpProfileDialogTerminate",profile_term},
    {"sceNpProfileDialogGetResult",MOD_ENTRY(profile_result)},
    {"sceNpCommerceDialogInitialize",commerce_init}, {"sceNpCommerceDialogOpen",commerce_open},
    {"sceNpCommerceDialogUpdateStatus",commerce_status}, {"sceNpCommerceDialogTerminate",commerce_term},
    {"sceImeDialogInit",MOD_ENTRY(ime_init)}, {"sceImeDialogGetStatus",MOD_ENTRY(ime_status)}, {"sceImeDialogGetResult",MOD_ENTRY(ime_result)},
    {"sceImeDialogTerm",MOD_ENTRY(ime_term)}, {"sceImeDialogAbort",MOD_ENTRY(ime_term)},
    {"sceNpTrophyCreateContext",MOD_ENTRY(trophy_context)}, {"sceNpTrophyCreateHandle",MOD_ENTRY(trophy_handle)},
    {"sceNpTrophyRegisterContext",MOD_ENTRY(trophy_register)}, {"sceNpTrophyUnlockTrophy",MOD_ENTRY(trophy_unlock)},
    {"sceNpTrophyGetGameInfo",MOD_ENTRY(trophy_game_info)}, {"sceNpTrophyGetTrophyInfo",MOD_ENTRY(trophy_info)},
    {"sceNpTrophyGetTrophyUnlockState",MOD_ENTRY(trophy_unlock_state)}, {"sceNpTrophyAbortHandle",MOD_ENTRY(trophy_release)},
    {"sceNpTrophyDestroyHandle",MOD_ENTRY(trophy_release)}, {"sceNpTrophyDestroyContext",MOD_ENTRY(trophy_release)},
    {"scePlayGoInitialize",MOD_ENTRY(playgo_init)}, {"scePlayGoOpen",MOD_ENTRY(playgo_open)}, {"scePlayGoGetChunkId",MOD_ENTRY(playgo_chunk_ids)},
    {"scePlayGoGetLocus",MOD_ENTRY(playgo_locus)}, {"scePlayGoSetInstallSpeed",MOD_ENTRY(playgo_speed)},
    {"scePlayGoGetInstallSpeed",MOD_ENTRY(playgo_get_speed)}, {"scePlayGoGetProgress",MOD_ENTRY(playgo_progress)},
    {"scePlayGoSetToDoList",MOD_ENTRY(playgo_todo)}, {"scePlayGoClose",MOD_ENTRY(playgo_close)}, {"scePlayGoTerminate",MOD_ENTRY(playgo_terminate)},
    {"scePlayGoGetLanguageMask",MOD_ENTRY(playgo_get_languages)}, {"scePlayGoSetLanguageMask",MOD_ENTRY(playgo_set_languages)},
    {"sceMouseInit",MOD_ENTRY(ok_void)}, {"sceMouseOpen",MOD_ENTRY(mouse_open)}, {"sceMouseRead",MOD_ENTRY(mouse_read)}, {"sceMouseClose",MOD_ENTRY(mouse_close)},
    {"sceAudioInOpen",MOD_ENTRY(audio_in_open)},
    {"sceDiscMapIsRequestOnHDD",MOD_ENTRY(discmap_on_hdd)}, {"sceDiscMap_8A828CAEE7EDD5E9",MOD_ENTRY(discmap_8a82)},
    {"sceVoiceInit",MOD_ENTRY(ok_void)}, {"sceVoiceEnd",MOD_ENTRY(ok_void)},
    /* Knack: the pre-account-id (SDK 1.x) NP score, TUS and auth calls, offline as above. */
    {"sceNetCtlInit",MOD_ENTRY(ok_void)}, {"sceHttpCreateRequest",MOD_ENTRY(http_object)},
    {"sceNpAuthSetTimeout",MOD_ENTRY(ok_void)}, {"sceNpAuthWaitAsync",MOD_ENTRY(np_poll)},
    {"sceNpScoreRecordScoreAsync",MOD_ENTRY(np_signed_out)}, {"sceNpScoreGetRankingByNpIdAsync",MOD_ENTRY(np_signed_out)},
    {"sceNpScoreGetRankingByRangeAsync",MOD_ENTRY(np_signed_out)}, {"sceNpScorePollAsync",MOD_ENTRY(np_poll)},
    {"sceNpTusCreateNpTitleCtx",MOD_ENTRY(np_request_ctx)}, {"sceNpTusGetMultiUserVariable",MOD_ENTRY(np_signed_out)},
    {"sceNpTusGetMultiSlotVariable",MOD_ENTRY(np_signed_out)}, {"sceNpTusSetMultiSlotVariable",MOD_ENTRY(np_signed_out)},
};
uintptr_t runtime_services_resolve(const char *name) { return RUNTIME_LOOKUP(exports,name); }
