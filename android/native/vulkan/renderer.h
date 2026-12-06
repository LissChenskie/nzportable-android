// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "../motion_blur.h"
struct SDL_Window;
#ifdef __cplusplus
extern "C" {
#endif
/* Shared Vril render frontend sends native render data to this backend.
 * No GL context, GL driver calls or GL-on-Vulkan library is involved. */
typedef struct {float xyz[3],uv[2]; unsigned char color[4];} nzp_vk_vertex;
typedef struct {
    float mvp[16],mv[16],tm[16],fog[4],fogcolor[4],params[4];
    /* Temporal upscaler inputs (unused otherwise): previous-frame MVP of the same
     * geometry; motion[0] != 0 marks camera-locked geometry (weapon) with zero motion.
     * An all-zero prev_mvp means "no history": the renderer then uses mvp. */
    float prev_mvp[16],motion[4];
} nzp_vk_uniform;
typedef struct {
    int blend,depth,cull,offset;
    unsigned blend_src,blend_dst,depth_func,cull_face;
    int depth_write;
    float depth_near,depth_far,offset_factor,offset_units;
    int viewport[4];
} nzp_vk_raster;
typedef struct {unsigned buffer;size_t offset;int size;unsigned type;int stride;} nzp_vk_array;
/* Command counts describe CPU-side Vulkan recording, not GPU time or FPS. */
typedef struct {
    unsigned draws,pipeline_binds,viewport_sets,scissor_sets,depth_bias_sets;
    unsigned uniform_uploads,uniform_reuses,descriptor_binds;
    unsigned vertex_binds,index_binds; /* vkCmdBindVertexBuffers / vkCmdBindIndexBuffer actually issued */
} nzp_vk_command_stats;
/* CPU-side API blocking durations only. Excludes GPU execution and display. */
typedef struct {
    double fence_wait_ms,acquire_ms,queue_submit_ms,present_ms;
} nzp_vk_frame_timings;
int NZP_VK_Init(struct SDL_Window *window,const char *cache_directory,int validation);
void NZP_VK_Shutdown(void);
int NZP_VK_Active(void);
void NZP_VK_NotifySurfaceLost(void);
void NZP_VK_SetBenchmark(int enabled);
/* GPU timestamp queries cost commands and a readback per frame: record them only while a profiler reads NZP_VK_GPUTime(). */
void NZP_VK_SetGPUTiming(int enabled);
/* 1 while the world pass writes motion vectors, i.e. nzp_vk_uniform.prev_mvp is consumed; 0: callers may skip computing it. */
int NZP_VK_WantsMotionVectors(void);
/* Write the pipeline cache to disk (also done at shutdown). Call when the app goes to the background; with
 * only_if_changed it is a no-op unless pipelines were created since the last save. */
void NZP_VK_SaveCache(int only_if_changed);
/* Present with the surface's current transform (Mali: no compositor rotation).
 * Default on; env NZP_VK_PREROTATE=0 disables. Takes effect on the next frame. */
void NZP_VK_SetPreRotation(int enabled);
/* Test hook: rotate the offscreen benchmark target by n*90 degrees (-1 = off). */
void NZP_VK_SetTestRotation(int quarter_turns);
int NZP_VK_GetRotation(void);
/* Temporal upscaling (FSR 2.2-class Arm ASR). Used only while the 3D render scale is
 * below 100%. Returns/keeps 0 when the library is not built in or cannot be created. */
void NZP_VK_SetFSR(int enabled);
/* Upscaler selection while the 3D render scale is below 100%: 0 off, 1 Arm ASR (FSR 2.2 class, needs a
 * modern GPU), 2 "FSR Lite" (cheap single pass for old GPUs). */
void NZP_VK_SetUpscaler(int mode);
int NZP_VK_UpscalerSupported(int mode);
int NZP_VK_UpscalerState(void); /* of the selected mode: 0 off, 1 running, 2 unsupported, 3 turned itself off, 4 needs scale < 100% */
void NZP_VK_SetLiteSharpness(float value);
/* Lite variant: 0 auto (fast on ARM Mali), 1 fast (2 texture fetches/pixel), 2 quality (7 fetches + motion vectors). */
void NZP_VK_SetLiteQuality(int quality);
/* Row-major 3x3: this frame's Vulkan NDC (x,y,1) -> previous frame's homogeneous NDC (rotation-only). Once per frame. */
void NZP_VK_SetReprojection(const float *m9);
int NZP_VK_FSRActive(void);
int NZP_VK_FSRSupported(void);
int NZP_VK_FSRContextsCreated(void); /* diagnostics/tests: creating one is expensive */
/* 0 off, 1 running, 2 unsupported by this device, 3 turned itself off (failed or too slow), 4 on but render scale is 100% */
int NZP_VK_FSRState(void);
/* Camera of the current 3D view (vertical FOV in radians); call once per rendered frame. */
void NZP_VK_SetCamera(float near_plane,float far_plane,float fov_y_radians);
/* Discontinuity (teleport, level change): drop temporal history on the next frame. */
void NZP_VK_ResetHistory(void);
/* RCAS sharpening 0..1 (0 = off). */
void NZP_VK_SetFSRSharpness(float value);
/* Camera motion blur (see motion_blur.h for the settings). Safe to call every frame; turning it on/off or changing
 * the pass resolution rebuilds the targets, everything else applies on the next frame. Disabled: no extra target,
 * no motion-vector output, no pass. State: 0 off, 1 running, 2 unsupported (no independent blend), 3 waiting for rebuild. */
void NZP_VK_SetMotionBlur(const nzp_mblur_params *params);
int NZP_VK_MotionBlurState(void);
size_t NZP_VK_MotionBlurBytes(void); /* extra render-target memory the effect currently uses */
int NZP_VK_MotionBlurPath(void);      /* 0 off, 1 rotation only (no vector target, faster), 2 with motion vectors */
/* Test hook: use this frame interval (ms) instead of the measured one; 0 = measure. */
void NZP_VK_SetMotionBlurTestFrameTime(float ms);
unsigned long long NZP_VK_FrameSerial(void);
void NZP_VK_Finish(void);
unsigned long long NZP_VK_CompletedFrames(void);
int NZP_VK_BeginFrame(int vsync,int percent);
void NZP_VK_BeginUI(void);
void NZP_VK_EndFrame(void);
void NZP_VK_Draw(const nzp_vk_vertex *,int count,unsigned mode,
                 const nzp_vk_uniform *,const nzp_vk_raster *,unsigned texture);
int NZP_VK_DrawBuffers(const nzp_vk_array *,unsigned index_buffer,size_t offset,
                       int count,unsigned mode,const nzp_vk_uniform *,
                       const nzp_vk_raster *,unsigned texture,
                       const float *uv,const unsigned char *color);
int NZP_VK_DrawLightmappedBuffers(const nzp_vk_array *arrays,const nzp_vk_array *lightmap_uv,
    unsigned index_buffer,size_t offset,int count,const nzp_vk_uniform *,const nzp_vk_raster *,
    unsigned base_texture,unsigned lightmap_texture,const float *uv,const unsigned char *color);
void NZP_VK_Texture(unsigned id,int level,int x,int y,int w,int h,
                     unsigned format,unsigned type,const void *pixels,int replace,int alignment);
void NZP_VK_TextureFilter(unsigned id,unsigned name,int value);
void NZP_VK_DeleteTexture(unsigned id);
void NZP_VK_Buffer(unsigned id,size_t bytes,const void *data,int is_static);
void NZP_VK_DeleteBuffer(unsigned id);
void NZP_VK_Clear(unsigned mask,const float *color,float depth);
void NZP_VK_RequestCapture(const char *tga_path);
int NZP_VK_ReadPixels(int x,int y,int w,int h,void *rgba);
void NZP_VK_GetSize(int *w,int *h);
unsigned NZP_VK_MaxTextureSize(void);
double NZP_VK_GPUTime(void);
unsigned NZP_VK_ValidationErrors(void);
void NZP_VK_GetCommandStats(nzp_vk_command_stats *out);
void NZP_VK_GetFrameTimings(nzp_vk_frame_timings *out);
#ifdef __cplusplus
}
#endif
