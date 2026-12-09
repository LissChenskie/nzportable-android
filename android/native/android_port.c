// SPDX-License-Identifier: GPL-2.0-or-later
#include "nzportable_def.h"
#include "menu/menu_defs.h"
#include "platform/sdl/sdl_local.h"
#include "android_port.h"
#include "vulkan/renderer.h"
#include "touch_gameplay.h"
#include "thread_roles.h"
#include "jobs.h"
#include "perf_hint.h"
#include "touch_menu.h"
#include "i18n.h"
#include "menu/menu_defs.h"
#include <SDL_mixer.h>
#include <jni.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/resource.h>
#include <stdio.h>
#include <signal.h>
#include <unwind.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <android/api-level.h>



/* Persistent Android diagnostics. The Java side supplies getExternalFilesDir(). */
#define NZP_LOG_LIMIT (3u * 1024u * 1024u)
static char nzp_log_dir[PATH_MAX];
static int nzp_log_fd = -1;
static size_t nzp_log_bytes;
static pthread_mutex_t nzp_log_mutex = PTHREAD_MUTEX_INITIALIZER;
static SDL_LogOutputFunction nzp_previous_log;
static void *nzp_previous_log_userdata;

static void nzp_android_log_output(void *userdata, int category,
                                  SDL_LogPriority priority, const char *message)
{
    if (nzp_previous_log)
        nzp_previous_log(nzp_previous_log_userdata, category, priority, message);
    if (!message || nzp_log_fd < 0) return;
    pthread_mutex_lock(&nzp_log_mutex);
    if (nzp_log_bytes < NZP_LOG_LIMIT) {
        size_t len = strlen(message);
        size_t left = NZP_LOG_LIMIT - nzp_log_bytes;
        if (len > left) len = left;
        if (len) {
            ssize_t n = write(nzp_log_fd, message, len);
            if (n > 0) nzp_log_bytes += (size_t)n;
        }
        if (nzp_log_bytes < NZP_LOG_LIMIT) {
            if (write(nzp_log_fd, "\n", 1) == 1) nzp_log_bytes++;
        }
    }
    pthread_mutex_unlock(&nzp_log_mutex);
}

typedef struct { int fd; int count; } nzp_unwind_state;
static _Unwind_Reason_Code nzp_unwind_frame(struct _Unwind_Context *ctx, void *opaque)
{
    nzp_unwind_state *state = (nzp_unwind_state *)opaque;
    uintptr_t pc = (uintptr_t)_Unwind_GetIP(ctx);
    char line[64];
    int n = snprintf(line, sizeof(line), "  pc=%p\n", (void *)pc);
    if (n > 0) (void)write(state->fd, line,
        (size_t)n < sizeof(line) ? (size_t)n : sizeof(line));
    if (++state->count >= 32) return _URC_END_OF_STACK;
    return _URC_NO_REASON;
}

static void nzp_android_crash_signal(int sig, siginfo_t *info, void *context)
{
    (void)context;
    if (nzp_log_fd >= 0) {
        char line[192];
        int n = snprintf(line, sizeof(line),
            "\n=== NATIVE CRASH: signal=%d address=%p ===\n",
            sig, info ? info->si_addr : NULL);
        if (n > 0) (void)write(nzp_log_fd, line,
            (size_t)n < sizeof(line) ? (size_t)n : sizeof(line));
        nzp_unwind_state state = { nzp_log_fd, 0 };
        (void)_Unwind_Backtrace(nzp_unwind_frame, &state);
        (void)write(nzp_log_fd, "\n", 1);
        (void)fsync(nzp_log_fd);
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

static void nzp_android_install_crash_handlers(void)
{
    const int signals[] = { SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE, SIGTRAP };
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = nzp_android_crash_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_SIGINFO | SA_RESETHAND;
    for (unsigned i = 0; i < sizeof(signals)/sizeof(signals[0]); ++i)
        sigaction(signals[i], &action, NULL);
}

JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeSetLogDirectory(
        JNIEnv *env, jclass unused, jstring directory)
{
    (void)unused;
    if (!directory) return;
    const char *path = (*env)->GetStringUTFChars(env, directory, NULL);
    if (!path) return;
    snprintf(nzp_log_dir, sizeof(nzp_log_dir), "%s", path);
    (*env)->ReleaseStringUTFChars(env, directory, path);

    char last[PATH_MAX], previous[PATH_MAX];
    snprintf(last, sizeof(last), "%s/nzp-last-run.log", nzp_log_dir);
    snprintf(previous, sizeof(previous), "%s/nzp-previous-run.log", nzp_log_dir);
    if (nzp_log_fd >= 0) close(nzp_log_fd);
    (void)rename(last, previous);
    nzp_log_fd = open(last, O_CREAT | O_TRUNC | O_WRONLY | O_APPEND, 0600);
    nzp_log_bytes = 0;
    if (nzp_log_fd >= 0) {
        char header[256];
        int n = snprintf(header, sizeof(header),
            "NZPortable Android run log; SDK=%d; ABI=%s\n",
            (int)android_get_device_api_level(),
            sizeof(void*) == 8 ? "arm64" : "arm32");
        if (n > 0) {
            (void)write(nzp_log_fd, header,
                (size_t)n < sizeof(header) ? (size_t)n : sizeof(header));
            nzp_log_bytes = (size_t)n;
        }
        SDL_LogGetOutputFunction(&nzp_previous_log, &nzp_previous_log_userdata);
        SDL_LogSetOutputFunction(nzp_android_log_output, NULL);
        nzp_android_install_crash_handlers();
    }
}

typedef struct {float x,y,r;int key;const char *label;} touch_button;
// Coordinates normalized to the rendered area, with radii relative to height.
static const touch_button buttons[]={
    {.87f,.56f,.090f,K_MOUSE1,"FIRE"},{.73f,.63f,.065f,K_MOUSE2,"AIM"},
    {.91f,.83f,.065f,' ',"JUMP"},{.76f,.84f,.060f,'r',"RELOAD"},
    {.64f,.85f,.060f,'e',"USE"},{.60f,.66f,.055f,'q',"SWAP"},
    {.88f,.32f,.055f,'v',"KNIFE"},{.72f,.33f,.055f,'g',"NADE"},
    {.29f,.82f,.055f,K_SHIFT,"RUN"},{.94f,.10f,.050f,K_ESCAPE,"MENU"}
};
enum { BUTTONS=sizeof(buttons)/sizeof(buttons[0]), FINGERS=16 };
typedef struct {SDL_FingerID id;int active,role;float x,y;} touch_finger;
static touch_finger fingers[FINGERS];
static int button_refs[BUTTONS], foreground=1, thermal, touch_visible=1;
static float move_x,move_y,move_origin_x,move_origin_y,look_x,look_y;
static jmethodID thermal_method, touch_method;
static volatile int external_touch;static int last_touch_mode=-1,last_touch_policy=-1;
/* 0 auto: overlay unless a controller is detected; 1 always on (default); 2 off. */
cvar_t touch_overlay={"touch_overlay","1",true};
/* 1: the left stick appears under the thumb (floating), 0: the fixed RetroTouch stick. Archived. */
cvar_t touch_dynamic_stick={"touch_dynamic_stick","1",true};
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeTouchOverlayShown(JNIEnv *env,jclass unused,jboolean shown,jboolean controller,jint policy){
    (void)env;(void)unused;external_touch=shown?1:0;
    SDL_Log("NZP_TOUCH overlay_shown=%d controller_detected=%d policy=%d",(int)shown,(int)controller,(int)policy);
}
static TouchSprintState touch_sprint;
static int touch_pressed[BUTTONS];
static cvar_t touch_auto_sprint={"touch_auto_sprint","1",true};
enum { NZP_TOUCH_ACTION=0x4e5a10, NZP_TOUCH_MOVE=0x4e5a11,
       NZP_TOUCH_LOOK=0x4e5a12, NZP_TOUCH_NEUTRAL=0x4e5a13,
       NZP_LAN_CONNECT=0x4e5a14, NZP_LAN_NAME=0x4e5a15,
       NZP_LAN_PLAYER_NAME=0x4e5a16, NZP_AUDIO_FOCUS=0x4e5a17 };
static intptr_t float_bits(float f) { uint32_t bits; memcpy(&bits,&f,sizeof(bits)); return (intptr_t)bits; }
static float bits_float(const void *p) { uint32_t bits=(uint32_t)(uintptr_t)p;float f;memcpy(&f,&bits,sizeof(f));return f; }
static void push_touch(int code, intptr_t a, intptr_t b) {
    if (!SDL_WasInit(SDL_INIT_EVENTS)) return;
    SDL_Event e;SDL_zero(e);e.type=SDL_USEREVENT;e.user.code=code;
    e.user.data1=(void*)a;e.user.data2=(void*)b;SDL_PushEvent(&e);
}
/* Touch actions must use game commands, not keyboard bindings.
 * The imported config.cfg may not bind E to +use (door / wall purchase).
 * All actions run on the SDL engine thread after receiving the UI event.
 */
static const char *Android_ActionCommand(int key)
{
    switch(key) {
    case K_MOUSE1: return Touch_ActionCommand("fire");
    case K_MOUSE2: return Touch_ActionCommand("aim");
    case ' ': return Touch_ActionCommand("jump");
    case 'r': return Touch_ActionCommand("reload");
    case 'e': return Touch_ActionCommand("use");
    case 'q': return Touch_ActionCommand("swap");
    case 'v': return Touch_ActionCommand("knife");
    case 'g': return Touch_ActionCommand("nade");
    default: return NULL;
    }
}
static void Android_SendSprint(int impulse)
{
    if (impulse == 23) Cbuf_AddText("impulse 23\n");
    else if (impulse == 24) Cbuf_AddText("impulse 24\n");
}
static void Android_UpdateSprint(void)
{
    int playing=(key_dest==key_game && cls.state==ca_connected &&
                 cls.signon==SIGNONS && !cl.paused && foreground);
    int impulse=TouchSprint_Update(&touch_sprint,move_x,move_y,
                                   touch_auto_sprint.value!=0,playing);
    Android_SendSprint(impulse);
}
static void Android_EmitTouchAction(int key,int down)
{
    if(key==K_ESCAPE) {
        Key_Event(K_ESCAPE,down);
        return;
    }
    if(key==K_SHIFT) {
        touch_sprint.manual_requested=down;
        Android_UpdateSprint();
        return;
    }
    const char *command=Android_ActionCommand(key);
    if(!command)return;
    /* Commands carry a synthetic, per-action key id. Do not let
     * simultaneous firing and +use share a KeyDown slot. */
    int idx=key==K_MOUSE1?0:key==K_MOUSE2?1:key==' '?2:
            key=='r'?3:key=='e'?4:key=='q'?5:key=='v'?6:7;
    if(!!touch_pressed[idx]==!!down)return;
    if(down && (key_dest!=key_game || cls.state!=ca_connected))return;
    touch_pressed[idx]=down;
    char line[56];
    snprintf(line,sizeof(line),"%c%s %d\n",
             down?'+':'-',command+1,400+idx);
    Cbuf_AddText(line);
}
static int touch_action_key(const char *id) {
    if (!strcmp(id,"fire"))return K_MOUSE1;
    if (!strcmp(id,"aim"))return K_MOUSE2;
    if (!strcmp(id,"jump"))return ' ';
    if (!strcmp(id,"reload"))return 'r';
    if (!strcmp(id,"use"))return 'e';
    if (!strcmp(id,"swap"))return 'q';
    if (!strcmp(id,"run"))return K_SHIFT;
    if (!strcmp(id,"knife"))return 'v';
    if (!strcmp(id,"nade"))return 'g';
    if (!strcmp(id,"menu"))return K_ESCAPE;
    return 0;
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeTouchAction(
        JNIEnv *env,jclass unused,jstring name,jboolean down) {
    (void)unused;if(!name)return;
    /* Action ids are short ASCII words: copy into a stack buffer instead of GetStringUTFChars (a heap copy per button event). */
    char id[16];const jsize length=(*env)->GetStringLength(env,name);
    if(length<=0||length>=(jsize)sizeof(id))return;
    (*env)->GetStringUTFRegion(env,name,0,length,id);id[length]=0;
    int key=touch_action_key(id);
    if(key)push_touch(NZP_TOUCH_ACTION,key,down?1:0);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeTouchMove(
        JNIEnv *env,jclass unused,jfloat x,jfloat y) {
    (void)env;(void)unused;push_touch(NZP_TOUCH_MOVE,float_bits(x),float_bits(y));
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeTouchLook(
        JNIEnv *env,jclass unused,jfloat x,jfloat y) {
    (void)env;(void)unused;push_touch(NZP_TOUCH_LOOK,float_bits(x),float_bits(y));
}
static void Android_LanDialog(const char *method) {
    JNIEnv *env=SDL_AndroidGetJNIEnv();
    jobject activity=SDL_AndroidGetActivity();
    if(!env || !activity)return;
    jclass cls=(*env)->GetObjectClass(env,activity);
    jmethodID mid=(*env)->GetMethodID(env,cls,method,"()V");
    if(mid)(*env)->CallVoidMethod(env,activity,mid);
    if((*env)->ExceptionCheck(env))(*env)->ExceptionClear(env);
    (*env)->DeleteLocalRef(env,cls);
    (*env)->DeleteLocalRef(env,activity);
}
void Android_RequestLANAddress(void) {Android_LanDialog("openLanAddressDialog");}
void Android_RequestLANName(void) {Android_LanDialog("openLanServerNameDialog");}
static void Android_QueueLanString(JNIEnv *env,jstring value,int code) {
    if(!value)return;
    const char *bytes=(*env)->GetStringUTFChars(env,value,NULL);
    if(!bytes)return;
    size_t len=strlen(bytes);
    char *copy=malloc(len+1);
    if(copy)memcpy(copy,bytes,len+1);
    (*env)->ReleaseStringUTFChars(env,value,bytes);
    if(!copy)return;
    SDL_Event event;SDL_zero(event);event.type=SDL_USEREVENT;
    event.user.code=code;event.user.data1=copy;
    if(SDL_PushEvent(&event)<0)free(copy);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeLanConnect(
    JNIEnv *env,jclass unused,jstring value) {
    (void)unused;Android_QueueLanString(env,value,NZP_LAN_CONNECT);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeLanSetName(
    JNIEnv *env,jclass unused,jstring value) {
    (void)unused;Android_QueueLanString(env,value,NZP_LAN_NAME);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeLanSetPlayerName(
    JNIEnv *env,jclass unused,jstring value) {
    (void)unused;Android_QueueLanString(env,value,NZP_LAN_PLAYER_NAME);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeAudioFocus(
        JNIEnv *env,jclass unused,jboolean has) {
    (void)env;(void)unused;push_touch(NZP_AUDIO_FOCUS,has?1:0,0);
}
JNIEXPORT void JNICALL Java_org_nzportable_android_GameActivity_nativeTouchNeutral(
        JNIEnv *env,jclass unused) {
    (void)env;(void)unused;push_touch(NZP_TOUCH_NEUTRAL,0,0);
}

cvar_t touch_sensitivity={"touch_sensitivity","1.0",true};   /* shared with the settings screen */
cvar_t nzp_profile={"nzp_profile","0",true};
/* Pin the game thread to the performance cores / background work to the efficiency cores (big.LITTLE). */
static cvar_t nzp_cpu_affinity={"nzp_cpu_affinity","1",true};
extern cvar_t cl_maxfps;
extern void Host_WriteConfiguration(void);
extern void SNDDMA_SetPaused(int paused);

int Android_ThermalStatus(void){return thermal;}
/* No thermal FPS or quality downgrade. 0 = explicit unlimited. */
int Android_FrameRate(void) {
    /* Android THERMAL_STATUS_CRITICAL=4, EMERGENCY=5, SHUTDOWN=6.
     * Preserve FULL native resolution and all effects. Only when hardware
     * declares a critical thermal emergency, temporarily pace frames more
     * slowly. Never enforce a secret 30/45 FPS cap at normal temperatures. */
    int user_limit=cl_maxfps.value<1.f?0:(int)cl_maxfps.value;
    if(user_limit>500)user_limit=500;
    int safety_limit=thermal>=5?30:thermal>=4?45:0;
    if(safety_limit && (!user_limit || user_limit>safety_limit))
        return safety_limit;
    return user_limit;
}
int Android_Foreground(void){return foreground;}
extern cvar_t r_vsync;
/* With vsync on, presenting already paces the loop to the display. A second CPU timer at the same rate (cl_maxfps 60 on a
 * 60 Hz panel) drifts against the real refresh period and drops or repeats a frame every few seconds. The sleep limiter is
 * therefore only needed when the cap is below the refresh rate (30/45 fps, thermal safety, 60 fps on a 90/120 Hz panel). */
static float display_refresh_hz(void){
    static Uint64 checked;static float hz=60.f;Uint64 now=SDL_GetTicks64();
    if(!checked||now-checked>2000){
        SDL_DisplayMode mode;checked=now?now:1;
        if(SDL_GetCurrentDisplayMode(0,&mode)==0&&mode.refresh_rate>0)hz=(float)mode.refresh_rate;
    }
    return hz;
}
int Android_VSyncPacesFrames(int fps_limit){
    return r_vsync.value!=0.f&&fps_limit>0&&(float)fps_limit>=display_refresh_hz()-0.5f;
}
/* Frame budget for the ADPF hint: the cap, or the display period when uncapped. */
void Android_ReportFrameWork(double work_ms){
    const int limit=Android_FrameRate();const float hz=limit>0?(float)limit:display_refresh_hz();
    nzp_vk_frame_timings t;NZP_VK_GetFrameTimings(&t);
    /* time spent blocked in fence/acquire/present is waiting for the GPU or the display, not work */
    double blocked=NZP_VK_Active()?t.fence_wait_ms+t.acquire_ms+t.present_ms:0.0;
    double work=work_ms-blocked;if(work<0.0)work=0.0;
    NZP_PerfHint_Frame((int64_t)(work*1e6),(int64_t)(1e9/(hz>1.f?hz:60.f)));
}
/* Runs before Host_Init so loading and renderer start-up already use the right cores. */
void Android_ThreadInit(void){
    nzp_threads_init();
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH); /* Java Process priority; allowed for apps */
    nzp_thread_apply_role(NZP_ROLE_GAME);
    nzp_jobs_init();
}
void Android_Init(void){
    tm_set_translator(I18N_Translate);   /* touch menus translate before they wrap text; the language itself loads in Draw_Init */
    Cvar_RegisterVariable(&nzp_cpu_affinity);
    nzp_threads_set_affinity_enabled(nzp_cpu_affinity.value!=0);
    nzp_thread_apply_role(NZP_ROLE_GAME); /* re-apply with the saved cvar value */
    Cvar_RegisterVariable(&touch_sensitivity);
    Cvar_RegisterVariable(&touch_auto_sprint);
    Cvar_RegisterVariable(&nzp_profile);Cvar_RegisterVariable(&touch_overlay);Cvar_RegisterVariable(&touch_dynamic_stick);
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS,"0");
    SDL_Log("Android device profile: native drawable + user-selected 3D scale");
}
void Android_ResetTouch(void){
    for(int i=0;i<BUTTONS;i++){
        if(button_refs[i])Android_EmitTouchAction(buttons[i].key,false);
        button_refs[i]=0;
    }
    const int keys[]={K_MOUSE1,K_MOUSE2,' ','r','e','q','v','g'};
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++)
        if(touch_pressed[i])Android_EmitTouchAction(keys[i],false);
    Android_SendSprint(TouchSprint_Stop(&touch_sprint));
    memset(fingers,0,sizeof(fingers));move_x=move_y=look_x=look_y=0;
}
static void reset_input(void){Android_ResetTouch();IN_ClearPendingInput();}
static void suspend_game(void){
    foreground=0;reset_input();
    if(key_dest==key_game){Key_Event(K_ESCAPE,true);Key_Event(K_ESCAPE,false);}
    Host_WriteConfiguration();Mix_PauseMusic();SNDDMA_SetPaused(1);
    if(NZP_VK_Active())NZP_VK_SaveCache(1); /* the process may be killed while in the background */
}
static int audio_focus=1;
static void resume_game(void){foreground=1;reset_input();if(audio_focus){SNDDMA_SetPaused(0);if(!music_paused)Mix_ResumeMusic();}}
static int hit_button(float x,float y){
    float aspect=(float)vid.width/fmaxf(1.f,vid.height);
    for(int i=0;i<BUTTONS;i++){float dx=(x-buttons[i].x)*aspect,dy=y-buttons[i].y;
        if(dx*dx+dy*dy<buttons[i].r*buttons[i].r)return i;}
    return -1;
}
static int role_in_use(int role){for(int i=0;i<FINGERS;i++)if(fingers[i].active&&fingers[i].role==role)return 1;return 0;}
static void update_move(float x,float y){
    float aspect=(float)vid.width/fmaxf(1.f,vid.height);
    move_x=(x-move_origin_x)*aspect/.12f;move_y=(move_origin_y-y)/.12f;
    float length=sqrtf(move_x*move_x+move_y*move_y);if(length>1){move_x/=length;move_y/=length;}
    Android_UpdateSprint();
}
static float menu_touch_start_x[FINGERS],menu_touch_start_y[FINGERS];
static void touch(const SDL_TouchFingerEvent *event){
    // A loading screen is not gameplay. Do not generate movement/attack actions;
    // tap to continue only after its precache and intro have finished.
    if (LoadingScreen_IsWaiting()) {
        if (event->type == SDL_FINGERDOWN) {
            Key_Event(K_ENTER, true);
            Key_Event(K_ENTER, false);
        }
        return;
    }
    touch_finger *f=NULL;
    for(int i=0;i<FINGERS;i++)if(fingers[i].active&&fingers[i].id==event->fingerId){f=&fingers[i];break;}
    if(event->type==SDL_FINGERDOWN){
        if(f)return;
        for(int i=0;i<FINGERS;i++)if(!fingers[i].active){f=&fingers[i];break;}if(!f)return;
        f->active=1;f->id=event->fingerId;f->x=event->x;f->y=event->y;f->role=-4;
        touch_visible=1;IN_SetActiveDevice(IN_DEVICE_KEYBOARD_MOUSE);Menu_SetInputDevice(IN_DEVICE_KEYBOARD_MOUSE);
        if(key_dest!=key_game){
            /* The settings screen is a touch screen of its own: it gets the raw finger. */
            if(m_state==m_configuration){f->role=-6;Menu_TouchSettings_Finger(0,event->x,event->y);return;}
            /* The other menus (main, pause, maps, lobby...) are touch screens as well. */
            if(Menu_TouchScreens_Handles(m_state)){f->role=-8;Menu_TouchScreens_Finger(0,event->x,event->y);return;}
            /* Every other menu: touching only highlights; the button fires when the finger is released on it, so a
             * wrong touch can be slid away from. Sliders (consumed by MouseButton) still follow the finger. */
            f->role=-3;Menu_MouseMove(event->x*vid.width,event->y*vid.height);
            if(Menu_MouseButton(event->x*vid.width,event->y*vid.height,true))return;
            f->role=-7;menu_touch_start_x[f-fingers]=event->x;menu_touch_start_y[f-fingers]=event->y;return;
        }
        /* Gameplay touch input belongs to the RetroTouch overlay. The old engine buttons/stick/look are gone;
         * raw touches in game are ignored (the overlay consumes them while it is visible). */
        f->active=0;
        return;
    }
    if(!f)return;
    if(event->type==SDL_FINGERUP){
        if(f->role>=0&&button_refs[f->role]>0&&--button_refs[f->role]==0)Android_EmitTouchAction(buttons[f->role].key,false);
        if(f->role==-1){move_x=move_y=0;Android_UpdateSprint();}
        if(f->role==-3)Menu_MouseButton(event->x*vid.width,event->y*vid.height,false);
        if(f->role==-6)Menu_TouchSettings_Finger(2,event->x,event->y);
        if(f->role==-8)Menu_TouchScreens_Finger(2,event->x,event->y);
        if(f->role==-7){
            /* released near where it went down, still on the highlighted button: that is a tap */
            const float dx=event->x-menu_touch_start_x[f-fingers],dy=event->y-menu_touch_start_y[f-fingers];
            if(dx*dx+dy*dy<.03f*.03f){Menu_MouseMove(event->x*vid.width,event->y*vid.height);Menu_ButtonPress();}
        }
        f->active=0;return;
    }
    if(f->role==-6){Menu_TouchSettings_Finger(1,event->x,event->y);}
    else if(f->role==-8){Menu_TouchScreens_Finger(1,event->x,event->y);}
    else if(f->role==-3 || f->role==-7){Menu_MouseMove(event->x*vid.width,event->y*vid.height);}
    else if(key_dest==key_game){
        if(f->role==-1)update_move(event->x,event->y);
        if(f->role==-2){look_x+=(event->x-f->x);look_y+=(event->y-f->y);}
    }
    f->x=event->x;f->y=event->y;
}
int Android_Event(const SDL_Event *event){
    switch(event->type){
        case SDL_USEREVENT:
            switch (event->user.code) {
                case NZP_TOUCH_ACTION:
                    Android_EmitTouchAction((int)(intptr_t)event->user.data1,
                                            (int)(intptr_t)event->user.data2);
                    return 1;
                case NZP_TOUCH_MOVE:
                    move_x=bits_float(event->user.data1);
                    move_y=-bits_float(event->user.data2);
                    Android_UpdateSprint();
                    return 1;
                case NZP_TOUCH_LOOK: {
                    float dx=bits_float(event->user.data1),dy=bits_float(event->user.data2);
                    int width=vid.width,height=vid.height;
                    // RetroTouch builds report relative look, either normalized or pixels.
                    if(fabsf(dx)>1.f)dx/=fmaxf(1.f,(float)width);
                    if(fabsf(dy)>1.f)dy/=fmaxf(1.f,(float)height);
                    look_x+=dx;look_y+=dy;return 1;
                }
                case NZP_TOUCH_NEUTRAL:Android_ResetTouch();return 1;
                case NZP_AUDIO_FOCUS:
                    audio_focus=(int)(intptr_t)event->user.data1!=0;
                    if(!audio_focus){Mix_PauseMusic();SNDDMA_SetPaused(1);}
                    else if(foreground){SNDDMA_SetPaused(0);if(!music_paused)Mix_ResumeMusic();}
                    return 1;
                case NZP_LAN_CONNECT: {
                    char *ip=(char *)event->user.data1;
                    Menu_LAN_ConnectAddress(ip);
                    free(ip);
                    return 1;
                }
                case NZP_LAN_NAME: {
                    char *name=(char *)event->user.data1;
                    Menu_LAN_SetName(name);
                    free(name);
                    return 1;
                }
                case NZP_LAN_PLAYER_NAME: {
                    char *name=(char *)event->user.data1;
                    Menu_LAN_SetPlayerName(name);
                    free(name);
                    return 1;
                }
                default:break;
            }
            break;
        case SDL_FINGERDOWN:case SDL_FINGERUP:case SDL_FINGERMOTION:
            if(Con_TouchEvent(event->type==SDL_FINGERDOWN?0:event->type==SDL_FINGERUP?2:1,
                              (long long)event->tfinger.fingerId,
                              event->tfinger.x*(float)vid.width,event->tfinger.y*(float)vid.height))return 1;
            touch(&event->tfinger);return 1;
        case SDL_APP_WILLENTERBACKGROUND:if(foreground)suspend_game();return 1;
        case SDL_APP_DIDENTERFOREGROUND:if(!foreground)resume_game();return 1;
        case SDL_APP_LOWMEMORY:SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,"Android low memory");return 1;
        case SDL_APP_TERMINATING:Host_WriteConfiguration();sdl_running=false;return 1;
        case SDL_CONTROLLERBUTTONDOWN:touch_visible=0;Android_ResetTouch();break;
        case SDL_CONTROLLERAXISMOTION:
            if(event->caxis.value>8192||event->caxis.value<-8192){touch_visible=0;Android_ResetTouch();}break;
        case SDL_WINDOWEVENT:
            if(event->window.event==SDL_WINDOWEVENT_FOCUS_LOST)reset_input();break;
        case SDL_KEYDOWN:case SDL_KEYUP:
            if(event->key.keysym.sym==SDLK_AC_BACK){Key_Event(K_ESCAPE,event->type==SDL_KEYDOWN);return 1;}break;
    }return 0;
}
void Android_TouchMove(float *x,float *y){if(fabsf(move_x)>.01f||fabsf(move_y)>.01f){*x=move_x;*y=move_y;}}
void Android_TouchLook(void){
    if(key_dest==key_game&&!cl.paused){
        float zoom=cl.stats[STAT_ZOOM]>0?.5f:1.f;
        cl.viewangles[YAW]-=look_x*180.f*touch_sensitivity.value*zoom;
        cl.viewangles[PITCH]+=look_y*100.f*touch_sensitivity.value*zoom;
        cl.viewangles[PITCH]=fmaxf(-70,fminf(80,cl.viewangles[PITCH]));
    }look_x=look_y=0;
}
/* Options menu: open the Java editor for the floating stick's zone and size. Called directly (not from the 1 s poll below) so
 * the button answers at once; the menu runs on the SDL thread, which owns a JNIEnv. */
void Android_OpenStickEditor(void){
    JNIEnv *env=SDL_AndroidGetJNIEnv();jobject activity=SDL_AndroidGetActivity();
    if(!env||!activity)return;
    jclass activity_class=(*env)->GetObjectClass(env,activity);
    jmethodID method=activity_class?(*env)->GetMethodID(env,activity_class,"openStickEditor","()V"):NULL;
    if(method)(*env)->CallVoidMethod(env,activity,method);
    if((*env)->ExceptionCheck(env))(*env)->ExceptionClear(env);
    if(activity_class)(*env)->DeleteLocalRef(env,activity_class);
    (*env)->DeleteLocalRef(env,activity);
}
void Android_Frame(void){
    static Uint64 thermal_poll,ui_poll,last_hot;Uint64 now=SDL_GetTicks64();
    /* Thermal monitoring is diagnostic only: never changes resolution/FPS.
     * Poll less often so JNI and main-thread wakeups cost less power. */
    int need_thermal=now-thermal_poll>=5000;
    int need_ui=now-ui_poll>=1000;
    if(!need_thermal&&!need_ui)return;
    JNIEnv *env=SDL_AndroidGetJNIEnv();jobject activity=SDL_AndroidGetActivity();
    if(!env||!activity)return;
    jclass activity_class=(*env)->GetObjectClass(env,activity);
    if(need_thermal) {
        thermal_poll=now;
        if(!thermal_method)thermal_method=(*env)->GetMethodID(env,activity_class,"getThermalStatus","()I");
        if(thermal_method){int value=(*env)->CallIntMethod(env,activity,thermal_method);
            if(!(*env)->ExceptionCheck(env)){
                if(value>=thermal){thermal=value;last_hot=now;}
                else if(now-last_hot>=30000){thermal=value;last_hot=now;}
            }}
    }
    if(need_ui) {
        ui_poll=now;
        int playing=host_initialized && key_dest==key_game && cls.state==ca_connected &&
                    cls.signon==SIGNONS && !cl.paused && !LoadingScreen_IsActive();
        // Re-evaluate controllers on the Java side, without reallocating the overlay.
        if(!touch_method)touch_method=(*env)->GetMethodID(env,activity_class,
            "setTouchControlsVisible","(ZI)V");
        if(touch_method && (last_touch_mode!=playing || last_touch_policy!=(int)touch_overlay.value)) {
            /* UI thread work only on a real menu/game transition or a policy change.
             * No periodic overlay redraws while the touch mode is unchanged. The Java side reports back
             * (nativeTouchOverlayShown) whether the overlay is really visible. */
            last_touch_policy=(int)touch_overlay.value;
            (*env)->CallVoidMethod(env,activity,touch_method,playing?JNI_TRUE:JNI_FALSE,(jint)last_touch_policy);
            last_touch_mode=playing;
        }
        /* Floating or fixed left stick: sent once at start and whenever the setting changes. */
        static jmethodID dynamic_method;static int last_dynamic=-1;
        if(!dynamic_method)dynamic_method=(*env)->GetMethodID(env,activity_class,"setDynamicStick","(Z)V");
        if(dynamic_method && last_dynamic!=(touch_dynamic_stick.value!=0.f)) {
            last_dynamic=touch_dynamic_stick.value!=0.f;
            (*env)->CallVoidMethod(env,activity,dynamic_method,last_dynamic?JNI_TRUE:JNI_FALSE);
        }
    }
    if((*env)->ExceptionCheck(env)){
        (*env)->ExceptionDescribe(env);(*env)->ExceptionClear(env);
    }
    (*env)->DeleteLocalRef(env,activity_class);(*env)->DeleteLocalRef(env,activity);
}
/* On-demand metrics. With profiling disabled, there are no allocations,
 * sorting or periodic logcat writes in the frame loop. FPS is counted from
 * actual rendered frames rather than CPU iterations rejected by Host_FilterTime. */
static int perf_compare_desc(const void *a,const void *b) {
    double v=*(const double*)a, w=*(const double*)b;
    return (v<w)?1:(v>w)?-1:0;
}
int Android_ProfileEnabled(void) { return nzp_profile.value>0.f; }
void Android_RecordFrame(double cpu_frame_ms) {
    static Uint64 last_report,last_render_timestamp;
    static double frame_time[2048],cpu_sum,cpu_max;
    static unsigned recorded,frames;
    static int last_r_frame;
    static nzp_render_stats_t totals;
    static struct rusage previous_usage;
    if(!Android_ProfileEnabled()) {
        last_report=last_render_timestamp=0;
        last_r_frame=r_framecount;
        recorded=frames=0;
        memset(&totals,0,sizeof(totals));
        cpu_sum=cpu_max=0.0;
        return;
    }
    Uint64 now=SDL_GetPerformanceCounter();
    double frequency=(double)SDL_GetPerformanceFrequency();
    if(!last_report) {
        last_report=now;
        getrusage(RUSAGE_SELF,&previous_usage);
    }
    if(r_framecount!=last_r_frame) {
        last_r_frame=r_framecount;
        frames++;
        cpu_sum+=cpu_frame_ms;
        if(cpu_frame_ms>cpu_max)cpu_max=cpu_frame_ms;
        nzp_render_stats_t sample;
        NZP_GLES_GetFrameStats(&sample);
        totals.draw_calls+=sample.draw_calls;
        totals.nonempty_flushes+=sample.nonempty_flushes;
        totals.texture_binds+=sample.texture_binds;
        totals.texture_parameter_changes+=sample.texture_parameter_changes;
        totals.shader_switches+=sample.shader_switches;
        totals.uniform_updates+=sample.uniform_updates;
        totals.buffer_uploads+=sample.buffer_uploads;
        totals.vertex_upload_bytes+=sample.vertex_upload_bytes;
        totals.index_upload_bytes+=sample.index_upload_bytes;
        totals.skipped_state_changes+=sample.skipped_state_changes;
        if(last_render_timestamp&&recorded<2048)
            frame_time[recorded++]=1000.0*(now-last_render_timestamp)/frequency;
        last_render_timestamp=now;
    }
    double elapsed=(double)(now-last_report)/frequency;
    if(elapsed<5.0)return;
    /* Descending sort: worst frame times first. No allocations and only
     * once every five seconds while the optional profiler is enabled. */
    qsort(frame_time,recorded,sizeof(frame_time[0]),perf_compare_desc);
    unsigned n1=recorded?(unsigned)ceil((double)recorded*0.01):0;
    if(n1<1&&recorded)n1=1;
    unsigned p99=n1?n1-1:0;
    unsigned p95=recorded?(unsigned)ceil(recorded*0.05)-1:0;
    unsigned p50=recorded?(unsigned)ceil(recorded*0.50)-1:0;
    if(recorded && p50>=recorded)p50=recorded-1;
    double worst_sum=0;
    for(unsigned i=0;i<n1;i++)worst_sum+=frame_time[i];
    double low=n1&&worst_sum>0?1000.0*n1/worst_sum:0.0;
    struct rusage usage;
    getrusage(RUSAGE_SELF,&usage);
    double cpu_seconds=(usage.ru_utime.tv_sec-previous_usage.ru_utime.tv_sec)+
        (usage.ru_utime.tv_usec-previous_usage.ru_utime.tv_usec)*0.000001+
        (usage.ru_stime.tv_sec-previous_usage.ru_stime.tv_sec)+
        (usage.ru_stime.tv_usec-previous_usage.ru_stime.tv_usec)*0.000001;
    previous_usage=usage;
    int world_width=0,world_height=0;
    extern void VID_GetWorldResolution(int *w,int *h);
    VID_GetWorldResolution(&world_width,&world_height);
    double f=frames?(double)frames:1.0;
    SDL_Log("NZP_PERF fps=%.2f low_1pct_fps=%.2f frame_p50_ms=%.3f "
            "frame_p95_ms=%.3f frame_p99_ms=%.3f cpu_ms_avg=%.3f "
            "cpu_ms_max=%.3f draw_calls_per_frame=%.2f "
            "flushes_per_frame=%.2f texture_binds_per_frame=%.2f "
            "texture_params_per_frame=%.2f shader_switches_per_frame=%.2f "
            "uniform_updates_per_frame=%.2f vbo_uploads_per_frame=%.2f "
            "vbo_upload_kib_per_frame=%.2f ibo_upload_kib_per_frame=%.2f "
            "skipped_states_per_frame=%.2f "
            "cpu_percent_one_core=%.2f rss_peak_kb=%ld "
            "native=%dx%d world=%dx%d thermal=%d fps_cap=%d backend=%s gpu_ms_last_completed=%.3f",
            frames/elapsed,low,
            recorded?frame_time[p50]:0.0,
            recorded?frame_time[p95]:0.0,
            recorded?frame_time[p99]:0.0,
            cpu_sum/f,cpu_max,totals.draw_calls/f,
            totals.nonempty_flushes/f,totals.texture_binds/f,
            totals.texture_parameter_changes/f,totals.shader_switches/f,
            totals.uniform_updates/f,totals.buffer_uploads/f,
            totals.vertex_upload_bytes/(1024.0*f),
            totals.index_upload_bytes/(1024.0*f),
            totals.skipped_state_changes/f,
            100.0*cpu_seconds/elapsed,(long)usage.ru_maxrss,
            vid.width,vid.height,world_width,world_height,thermal,Android_FrameRate(),
            NZP_VK_Active()?"Vulkan":"GLES2",NZP_VK_Active()?NZP_VK_GPUTime():-1.0);
    frames=recorded=0;cpu_sum=cpu_max=0.0;
    memset(&totals,0,sizeof(totals));
    last_report=now;
}

/* The old engine-drawn touch controls were removed; the RetroTouch overlay is the only gameplay control. */
void Android_DrawTouch(void){}
