// SPDX-License-Identifier: GPL-2.0-or-later
// CPU cost of recording many BSP-style draws (indexed groups sharing one vertex page and one index buffer, several textures,
// frequently changing uniforms) through the Vulkan backend. Measures only the time spent inside NZP_VK_DrawBuffers on the
// calling thread: not GPU time, not Mali. Software Vulkan (Mesa) is a host correctness/CPU-overhead target only.
#include <SDL.h>
#include "vulkan/renderer.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
static nzp_vk_uniform uniform(){nzp_vk_uniform u{};for(int i=0;i<4;i++)u.mvp[i*5]=u.mv[i*5]=u.tm[i*5]=1;u.params[0]=u.params[1]=1;u.params[2]=-1;return u;}
int main(int argc,char **argv){
    const int draws=argc>1?atoi(argv[1]):1500,frames=argc>2?atoi(argv[2]):300,group=argc>3?atoi(argv[3]):1,uperiod=argc>4?atoi(argv[4]):2;
    // group: consecutive draws sharing a texture (BSP texture chains); uperiod: a new uniform block every uperiod draws (1 = entities).
    if(SDL_Init(SDL_INIT_VIDEO)!=0)return 1;SDL_Window *w=SDL_CreateWindow("bench",0,0,64,64,SDL_WINDOW_VULKAN|SDL_WINDOW_HIDDEN);if(!w)return 1;
    if(!NZP_VK_Init(w,"build/host-tests",0))return 1;
    NZP_VK_SetGPUTiming(0);
    // 4 vertex pages of 4096 vertices (xyz+uv interleaved, stride 20) and one index buffer of 3000 groups * 6 indices.
    const int vertices=4096;std::vector<float> page(vertices*5);for(int i=0;i<vertices;i++){page[i*5]=(i%64)/32.f-1;page[i*5+1]=(i/64)/32.f-1;page[i*5+2]=0;page[i*5+3]=0;page[i*5+4]=0;}
    for(unsigned id=1;id<=4;id++)NZP_VK_Buffer(id,page.size()*4,page.data(),1);
    std::vector<unsigned short> idx(draws*6);for(int i=0;i<draws;i++){const unsigned short b=(i*4)%(vertices-4);unsigned short q[6]={b,(unsigned short)(b+1),(unsigned short)(b+2),b,(unsigned short)(b+2),(unsigned short)(b+3)};for(int k=0;k<6;k++)idx[i*6+k]=q[k];}
    NZP_VK_Buffer(10,idx.size()*2,idx.data(),0);
    const unsigned char px[4]={200,100,50,255};
    for(unsigned t=20;t<40;t++)NZP_VK_Texture(t,0,0,0,1,1,0x1908,0x1401,px,1,1);
    nzp_vk_raster s{};s.blend_src=0x302;s.blend_dst=0x303;s.depth_func=0x203;s.depth_far=1;s.depth_write=1;s.depth=1;s.viewport[2]=64;s.viewport[3]=64;
    float uv[2]={};unsigned char color[4]={255,255,255,255};
    double total=0;
    for(int f=0;f<frames+30;f++){
        if(!NZP_VK_BeginFrame(0,100))return 1;
        const Uint64 t0=SDL_GetPerformanceCounter();
        for(int d=0;d<draws;d++){
            nzp_vk_uniform u=uniform();u.mvp[12]=(d/uperiod&1)*0.001f;
            nzp_vk_array a[3]={{1u+(unsigned)(d/400%4),0,3,0x1406,20},{1u+(unsigned)(d/400%4),12,2,0x1406,20},{}};
            if(!NZP_VK_DrawBuffers(a,10,(size_t)d*12,6,4,&u,&s,20+(d/group)%20,uv,color)){fprintf(stderr,"draw failed\n");return 1;}
        }
        const Uint64 t1=SDL_GetPerformanceCounter();
        NZP_VK_RequestCapture(nullptr);NZP_VK_EndFrame();
        if(f>=30)total+=1e6*double(t1-t0)/SDL_GetPerformanceFrequency();
    }
    nzp_vk_command_stats st{};NZP_VK_GetCommandStats(&st);
    printf("draws/frame=%d  CPU record time: %.3f us per draw  (%.2f ms per frame)  descriptor_binds=%u vertex_binds=%u index_binds=%u pipeline_binds=%u uniform_uploads=%u\n",
           draws,total/frames/draws,total/frames/1000.0,st.descriptor_binds,st.vertex_binds,st.index_binds,st.pipeline_binds,st.uniform_uploads);
    NZP_VK_Shutdown();SDL_DestroyWindow(w);return 0;
}
