# Native Vulkan 1.1 backend — Android test build

Status: experimental, hardware qualification pending. Based on the GLES2 Mali
optimization branch (`1a0d4c99`), preserving its native-resolution, touch, LAN,
UI scaling, frame limiting and QuakeC behavior. GLES2 remains available.

## Run

Import the same NZPortable data as before. In the Android launcher choose
**Vulkan 1.1 (test)**, press **Apply graphics API**, then Play. Alternatively,
Configuration → Video Options → fourth page → Graphics API, then restart the
app. Auto deliberately uses GLES2 until a driver/device combination has been
qualified on physical hardware. Unsupported Vulkan 1.1, initialization failures,
and an abnormal preceding Vulkan process exit select GLES2. The launcher can
reset the failure marker and change the API without entering the renderer.

Defaults remain 100% native resolution and VSync. Lower resolution is a user
choice, with a separate native-resolution HUD. No texture, distance, lighting,
particle or model quality settings are silently lowered by this change.

## Implemented rendering

`android/native/gles_compat.c` is now a shared Vril fixed-function **frontend**:
matrices, primitive expansion, color, fog and geometry batching are shared.
When Vulkan is active it sends native vertex/index/material data to
`android/native/vulkan/renderer.cpp`. It does not create a GL context or submit
GL driver calls. GLES2 continues to use its own existing shader/VBO implementation.
No GL4ES, ANGLE, Zink, OpenGL-on-Vulkan library or software renderer is shipped.
Android rejects CPU-type Vulkan devices; host Mesa is used only for tests.

The backend supports BSP/static GPU meshes and indexed draws, brush models,
animated models and textures, particles, sprites, water, sky, alpha discard,
ordered blending, linear/exp/exp2 fog, texture transforms, dynamic/animated
lightmap updates, the existing HUD/menu/text, and native UI over optional scaled
3D. Existing PVS/frustum traversal and gameplay/network code remain shared.

Opaque eligible BSP surfaces are grouped by page, animated base texture and
lightmap atlas. They use two samplers and two UV streams in one draw. The shader
preserves the original `DST_COLOR/SRC_COLOR` lightmap multiplication, including
fog-before-lightmap order and the diffuse attachment's 8-bit quantization.
Masked, water, underwater, emissive and special/debug paths retain their
existing dedicated rendering. `vk_single_pass 0` selects the reference two-pass
BSP path for comparison; default is 1. Shader specialization removes the second
sampling branch from ordinary materials.

## Source → implementation → verification

| Principle and technical source | Applied code | Evidence / remaining measurement |
|---|---|---|
| [Arm best-practices index](https://developer.arm.com/mobile-graphics-and-gaming/vulkan-api-best-practices-on-arm-gpus), [Khronos render-pass sample](https://docs.vulkan.org/samples/latest/samples/performance/render_passes/README.html): avoid unnecessary attachment memory traffic | Color CLEAR/STORE, depth CLEAR/DONT_CARE with transient image and lazy memory preference; redundant pre-draw clears skipped | Vulkan validation and pixel tests pass; external-memory bandwidth and energy savings require Mali counters |
| [Samsung pipeline recommendations](https://developer.samsung.com/galaxy-gamedev/resources/articles/usage.html): compile early, cache by state, persist driver-compatible cache | Common interleaved/BSP layouts and states prewarmed; cached key ignores irrelevant state; cache header vendor/device/UUID checked; atomic cache-file rename | Cache reload test; unexpected runtime pipeline misses are logged, not concealed; exhaustive no-stutter coverage not yet proven |
| [Samsung descriptor/buffer guidance](https://developer.samsung.com/galaxy-gamedev/resources/articles/usage.html), [Khronos descriptor sample](https://docs.vulkan.org/samples/latest/samples/performance/descriptor_management/README.html) | Dynamic UBO offsets aligned to queried limits; persistent frame mappings; reusable staging chunks; two fence-protected frame slots; texture descriptors kept immutable while referenced by submitted frames | Resource mutation/deletion and indexed draw tests under validation; no per-draw uniform descriptor rewrite |
| [VMA](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator), [quick start](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/quick_start.html) | VMA 3.1.0 suballocation, host-visible buffers with explicit flush/invalidate, device-preferred images; dynamic buffer/image versions reused only when no submitted frame retains them | Validation lifetime tests pass; memory footprint and allocation pressure on A51 remain to measure |
| [Khronos semaphore reuse](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html) | Acquire semaphores per frame slot, present-wait semaphores per swapchain image; queue submission fences protect resources | Repeated frames, resolution/VSync changes, surface recreation and shutdown tests pass |
| [SDL Vulkan surface API](https://wiki.libsdl.org/SDL2/CategoryVulkan), [Android Vulkan](https://developer.android.com/ndk/guides/graphics) | SDL loader/extensions/surface; queried device version, queues, formats, limits and presentation modes; OUT_OF_DATE/SURFACE_LOST recovery | SDL/Mesa surface-recreation test; real Android background/foreground and rotation still required |
| [Android orientation](https://developer.android.com/games/optimize/vulkan-prerotation) | Identity surface transform requested to retain SDL orientation; unsupported non-identity-only surfaces fall back to GLES2 | No untested shader pre-rotation is enabled; optimized pre-rotation remains future work |

The full Arm document linked by its index redirected to an inaccessible support
site in this environment. The corresponding attachment rules were studied in
the accessible Khronos sample and Samsung article; no claim of having read the
blocked document is made.

Also inspected [vkQuake](https://github.com/Novum/vkQuake) at
`2e2413e8b30631624fd92ee4d3be81c2010092e5`, specifically `Quake/r_passes.c`
attachment setup. Its GPL-2.0 render-pass approach informed the review; its
newer engine/SDL3/Vulkan architecture was not copied wholesale into Vril.
Vendored Volk and VMA retain their MIT license files and pinned revisions in
`dependencies.lock.json`.

## Benchmark and telemetry

Fourth video page offers explicit Balanced (60), Maximum (120), and Battery
Saver (30) presets. These change only FPS/VSync by the user's action.
Existing thermal protection and Android foreground sleeping remain in place.

**Offscreen Benchmark** renders 600 frames of the current scene without
acquiring/presenting swapchain images (Vulkan), or into a native FBO without
swapping (GLES2). It drains GPU work once at the end and appends
`nzp/renderer-benchmark.csv`. It restores the prior FPS/VSync/profiling settings.
It never changes world resolution or simulation timing. Use a recorded demo
with identical content/settings for repeatable comparison; a live scene alone
is not a controlled workload. Do not interact during the test.

CSV includes completed-frame throughput, submission-interval 1% low/P95/P99,
CPU render-thread time, and available Vulkan GPU draw-command-buffer timestamps.
The interval percentiles describe submission pacing, not independently sampled
per-frame presentation/completion latency. GPU samples arrive from completed
older frame slots and exclude the separate upload command buffer. Unsupported
GPU timing is -1. Neither throughput nor submission rate is display refresh.

The optional existing `NZP_PERF` log now identifies the active backend and last
completed Vulkan GPU draw duration.

### Draw-state command cache and CPU stall timing

The Vulkan backend now skips redundant `vkCmdBindPipeline`, viewport,
scissor, depth-bias and descriptor-set commands within the active render pass.
It also reuses the dynamic UBO offset when the complete uniform value is
unchanged. The cache is invalidated on each new command buffer/render pass,
including the transition to the native-resolution HUD. The fast last-pipeline
lookup keeps the existing persistent pipeline cache and full state-key map as
fallbacks. No image-quality defaults were changed.

`NZP_VK_GetCommandStats` exposes recorded draw count and the number of
pipeline, viewport, scissor, depth-bias and descriptor binds, plus uniform
uploads/reuses. These are CPU-side command counts, **not** GPU workload or FPS.
Host tests now exercise repeated uniforms and changed-uniform rebinds under
Vulkan validation.

For the real on-screen path, enable the existing `nzp_profile` option. Every
120 rendered Vulkan frames, logcat emits `NZP_VK_STAGES` with average CPU
wait times in `vkWaitForFences`, `vkAcquireNextImageKHR`, `vkQueueSubmit`,
and `vkQueuePresentKHR`, as well as draw and bind counts. These times are
API call durations; they are not GPU execution time and are **not additive**
to the independently measured frame time. Use GPU timestamps/counters for
the GPU side and Android frame-pacing tools for displayed frames.

A 600-frame `vid_benchmark` run also writes
`nzp/vulkan-stage-benchmark.csv` with average API times and command counts.
As the Vulkan offscreen benchmark does not acquire or present, its acquire
and present columns are expected to be zero. Use on-screen `NZP_VK_STAGES`
logs to diagnose presentation stalls. This new CSV does not alter the
existing `renderer-benchmark.csv` format.

**A51 baseline still required:** compare this branch against the merged main
using the same A51, thermal condition, map, camera, graphics settings and
native `vid_render_scale 100`. In particular verify whether the reduction
in CPU command recording actually changes the frame budget before attempting
more intrusive Vulkan resource or shader rewrites. The existing ADB scripts can collect logs,
process memory and thermal information. They do not magically measure GPU
bandwidth, power or all CPU allocations; those require device-specific tooling.

## Automated verification

- `tests/run_host_tests.sh`: existing GLES/EGL pixels, batching/matrices/fog,
  HUD reference comparison, touch actions/sprint, LAN parser/broadcast and ZIP
  installer tests.
- `tests/run_vulkan_tests.sh`: real SDL/Vulkan device with validation layers;
  pixels, fog, blending, packed textures, immutable in-flight texture updates,
  indexed static meshes, buffer deletion, optional world resolution/native HUD,
  offscreen completion counts, surface recreation, pipeline cache reload.
- The native two-pass and combined-lightmap synthetic images are compared
  across the full 64×64 image: tolerance one value per 8-bit channel.
- `tests/build_scene_smoke.py` builds the actual Vril engine on Linux with dummy Android services and
  pinned NZPortable data (`8edbcbfc…85cd`); it loaded `ndu` (Nacht der Untoten)
  using Vulkan and produced world/weapon/HUD screenshots with validation enabled.
  This is not an Android device or touch/lifecycle test.
- ARM64 and ARMv7 APK builds and signature/ZIP alignment checks are required.
  GitHub Actions contains independent GLES, Vulkan and APK jobs.

The full-engine smoke harness also completed a 600-frame Vulkan offscreen run,
verified CSV output and returned to presentation. The software-run CSV in
`docs/evidence/offscreen-benchmark-host.csv` is correctness evidence only; it
includes startup/capture overhead and is not an A51 or steady-state result.

### Controlled scene comparison (host correctness evidence)

The same fixed spawn view on `ndu`, with the test harness holding client time,
was captured at frame 240 using native Vulkan in both cases. Excluding the
changing FPS counter (top-left 250×70 pixels), the maximum channel difference
was **1/255**, mean absolute difference **0.000432** channel values, and no
pixel exceeded a one-value difference. Both runs reported zero validation
errors and clean Vulkan shutdown.

| Scene statistic | Two-pass reference | Combined eligible surfaces |
|---|---:|---:|
| Base/material draws | 10 | 12 |
| Remaining lightmap draws | 2 | 2 |
| Base/material indices | 1329 | 1329 |
| Separate lightmap indices | 1329 | 198 |

Pairing base textures with lightmap atlases increased material groups here.
The combined path reduced repeated lightmap geometry by 85.1%, **not** total
draw count. This is a measured workload change, not a measured Mali speedup.
Use `vk_single_pass 0/1` with matched demo runs to establish the actual tradeoff.

## Limits and physical A51 gate

There is no physical Galaxy A51 in this environment. A51 average FPS, 1% low,
P99, CPU/GPU frame times, memory bandwidth, energy and 30-minute thermal behavior
are **not measured**. Neither 120 internal FPS nor stable native-resolution 60
FPS is established. Host llvmpipe FPS must not be used to predict either result.

Before merging, test native 2400×1080 surface dimensions (actual usable surface
may exclude cutouts/bars), all menu/UI scales, optional lower resolutions,
masked textures, dynamic lights, water, particles, many zombies, purchases,
doors, weapons, LAN host/client, audio, background/resume, rotation, repeated
launches and GPU-driver failure recovery. Compare identical demo runs on GLES2
and Vulkan after thermal cooldown; record the CSV and ADB logs and capture
Mali bandwidth/energy data using supported hardware profilers.

Remaining engineering limits: auto has no physical-driver allowlist;
non-identity-only surfaces use GLES2; unknown pipeline state/layout combinations
can compile on first encounter; per-frame geometry/uniform arena is currently
16 MiB per slot and errors explicitly on exhaustion; CPU VM/physics SIMD or
parallelization was not guessed without profiling; performance/energy superiority
of this first Vulkan implementation is not yet demonstrated on Mali-G72 MP3.

## CPU-side recording and Android-integration pass (host-verified, not yet measured on a device)

What changed, and why (each item is a cost found by reading the hot path, not a guess):

| Area | Before | After |
| --- | --- | --- |
| Samplers | one `vkCreateSampler`/`vkDestroySampler` per texture (re-)upload; animated lightmaps re-upload every frame; risk of hitting `maxSamplerAllocationCount` (4000 on Mali) on big maps | immutable sampler cache keyed by filter/wrap/LOD; destroyed at shutdown only |
| Texture descriptor sets | `vkAllocateDescriptorSets` + `vkFreeDescriptorSets` per upload | free list; a set is recycled only after its last owning frame completed |
| Resource lookup | `std::map` (O(log n), pointer chasing) several times per draw | `std::unordered_map`; one lookup per resource |
| Keep-alive of in-flight resources | `shared_ptr` copy (atomic) per array per draw, unbounded vector growth | registered once per frame via a frame stamp |
| Draw record | ~700 B `DeferredDraw` built and copied twice per draw | direct call by reference; `DeferredDraw` only for camera-locked draws in the rotation-only motion-blur path |
| Index buffer | re-bound with a new offset for every BSP group | bound once at offset 0, groups use `firstIndex` |
| Vertex buffers | 4 bindings re-issued every draw; constant uv/colour written to the arena anew per draw (so a cache could never hit) | binding cache + per-frame dedupe of constant attributes: a BSP page binds once |
| Descriptor binds | 3 sets re-bound whenever the dynamic UBO offset or any texture changed | only the changed part (set 0 / sets 1-2), one call when both changed |
| Motion math | two 4x4 multiplies per flush for `prev_mvp` even when nothing reads it | skipped unless the world pass writes motion vectors (`NZP_VK_WantsMotionVectors`) |
| GPU timestamps | 2 timestamp writes + query reset + readback every frame | only while `nzp_profile`/`vid_benchmark` is on (`NZP_VK_SetGPUTiming`) |
| Pipeline cache | written only by a clean shutdown; lost when Android kills the process | also written on background and when a new map loads, if pipelines were created |
| Frame limiter | CPU `nanosleep` limiter on top of vsync (`cl_maxfps 60` on a 60 Hz panel): the two clocks drift and a frame is repeated now and then | limiter skipped when vsync is on and the cap is >= the display refresh; still used for 30/45 fps, thermal safety and 60 on 90/120 Hz panels |
| ADPF | none | `APerformanceHint` session via `dlsym` (Android 13+, no-op below), fed with frame work time excluding fence/acquire/present waits |
| Audio focus | none | `AudioFocusRequest` (API 26+): game audio pauses on focus loss, resumes on gain |
| Touch actions | `GetStringUTFChars` (heap copy) per button event | `GetStringUTFRegion` into a stack buffer |

`tests/vulkan_draw_bench.cpp` measures only the time spent in `NZP_VK_DrawBuffers` (CPU, host software Vulkan). Numbers from the
development container, baseline commit vs this change, 1500 indexed draws per frame:

| Scene shape | CPU per draw before | after | vertex / index binds per frame |
| --- | --- | --- | --- |
| BSP-like (12-draw texture chains, one MVP) | 0.28 us | 0.11 us | 1500 -> 4 / 1500 -> 1 |
| entity-like (new texture + MVP every draw) | 0.50 us | 0.35 us | 1500 -> 1500 / 1500 -> 1 |

These are x86 host numbers on a software rasteriser's command recorder. They show that fewer API calls and less copying
happen; they say nothing about GPU time or FPS on a Mali-G72, where each avoided Vulkan call is costlier than on the host.
Verify on the device with `nzp_profile 1` (`NZP_VK_STAGES` now also reports `vertex_binds_per_frame` and `index_binds_per_frame`).

Deliberately not done: Swappy (needs the AGDK Maven artifact, which cannot be built or verified here, and a 60 Hz panel with
FIFO and three swapchain images is already vsync-paced); partial dirty-rectangle lightmap uploads (the ping-pong image pool
would need per-image version tracking - the saving is a 64 KB copy); coalescing look/move events in atomics (breaks ordering
against `nativeTouchNeutral` for ~1 us per event).
