// SPDX-License-Identifier: GPL-2.0-or-later
// Android Dynamic Performance Framework (ADPF) hint session for the game thread. APerformanceHint_* exists from
// Android 13 (API 33) in libandroid.so; the app supports API 26+, so the symbols are resolved at run time and everything
// is a no-op on older systems (the Galaxy A51 runs Android 11). No thermal limit is touched: the hint only tells the
// governor how much CPU time a frame really needs, which lets it pick a lower clock when the frame is cheap.
#include "perf_hint.h"
#include <dlfcn.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <android/log.h>

typedef struct APerformanceHintManager APerformanceHintManager;
typedef struct APerformanceHintSession APerformanceHintSession;
static APerformanceHintManager *(*p_getManager)(void);
static APerformanceHintSession *(*p_create)(APerformanceHintManager *,const int32_t *,size_t,int64_t);
static int (*p_update)(APerformanceHintSession *,int64_t);
static int (*p_report)(APerformanceHintSession *,int64_t);
static APerformanceHintSession *session;
static int64_t current_target_ns;
static int tried;

int NZP_PerfHint_Active(void){return session!=NULL;}
static void start(int64_t target_ns){
    tried=1;
    void *lib=dlopen("libandroid.so",RTLD_NOW);if(!lib)return;
    p_getManager=(APerformanceHintManager*(*)(void))dlsym(lib,"APerformanceHint_getManager");
    p_create=(APerformanceHintSession*(*)(APerformanceHintManager*,const int32_t*,size_t,int64_t))dlsym(lib,"APerformanceHint_createSession");
    p_update=(int(*)(APerformanceHintSession*,int64_t))dlsym(lib,"APerformanceHint_updateTargetWorkDuration");
    p_report=(int(*)(APerformanceHintSession*,int64_t))dlsym(lib,"APerformanceHint_reportActualWorkDuration");
    if(!p_getManager||!p_create||!p_update||!p_report)return; /* Android < 13 */
    APerformanceHintManager *manager=p_getManager();if(!manager)return;
    const int32_t tid=(int32_t)syscall(SYS_gettid);
    session=p_create(manager,&tid,1,target_ns);
    if(session){current_target_ns=target_ns;__android_log_print(ANDROID_LOG_INFO,"NZPortable","NZP_ADPF hint session started target=%.2f ms",target_ns/1e6);}
}
void NZP_PerfHint_Frame(int64_t work_ns,int64_t target_ns){
    if(target_ns<=0||work_ns<0)return;
    if(!tried)start(target_ns);
    if(!session)return;
    if(target_ns!=current_target_ns){if(p_update(session,target_ns)==0)current_target_ns=target_ns;}
    p_report(session,work_ns);
}
