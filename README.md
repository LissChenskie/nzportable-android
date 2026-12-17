# NZPortable Android

[![Android APK CI](https://github.com/LissChenskie/nzportable-android/actions/workflows/android.yml/badge.svg?branch=main)](https://github.com/LissChenskie/nzportable-android/actions/workflows/android.yml)
[![Experimental release](https://img.shields.io/badge/release-experimental-orange)](https://github.com/LissChenskie/nzportable-android/releases)
[![License: GPL-2.0-or-later](https://img.shields.io/badge/license-GPL--2.0--or--later-blue)](third_party/vril/LICENSE)

An **experimental native Android port** of [Nazi Zombies: Portable (NZ:P)](https://github.com/nzp-team/nzportable), powered by the [Vril Engine](https://github.com/nzp-team/vril-engine), SDL2, a native OpenGL ES 2.0 renderer and a native Vulkan 1.1 renderer.

The port retains the original game logic, QuakeC virtual machine and networking architecture rather than emulating a PC executable.

The primary optimization and testing target is the **Samsung Galaxy A51 LTE** (Exynos 9611 / Mali-G72 MP3). The project focuses on native-resolution rendering, configurable graphics quality, mobile controls, local multiplayer and performance diagnostics.

> **Development status:** Android builds, automated renderer tests and host-side integration tests are available. LAN cooperative gameplay has also been tested in a real three-player local-network session. Compatibility, performance, battery consumption and visual correctness still need broader testing across Android devices and GPU drivers. No universal FPS target is guaranteed.

## Download

**Current experimental builds: [GitHub Releases](https://github.com/LissChenskie/nzportable-android/releases)**

Choose the APK matching your device:

| Download | Devices | Notes |
| --- | --- | --- |
| ARM64 (`arm64-v8a`) | Compatible 64-bit Android devices | Recommended |
| ARMv7 (`armeabi-v7a`) | Compatible 32-bit Android devices | Alternative |

Minimum Android API level: **26 (Android 8.0)**. Actual compatibility depends on the device and graphics drivers.

### Installation

1. Download and install the APK matching your device. ARM64 is recommended for modern devices.
2. Launch NZPortable.
3. Tap **Import game data from ZIP** and select a compatible NZPortable PC game-data archive. The archive must contain the `nzp` game folder and `progs.dat`.
4. Choose a graphics API in the launcher if necessary, then press **Play**.

**Graphics API:** Vulkan 1.1 is the default renderer. OpenGL ES 2.0 can be selected manually for devices where Vulkan is unavailable or performs poorly. The game does not automatically switch to GLES2 if Vulkan initialization fails.

The release APK does **not** include game data. Users must import their own compatible game-data archive.

### Updating

Release APKs use a permanent signing key and increasing `versionCode` values. New versions can be installed over existing installations.

Imported game data, custom maps, settings, language preferences and saves are stored in the application's private storage and are preserved during normal updates.

Builds signed before the permanent release key was introduced may require a one-time uninstall before installing a newer release. Uninstalling removes application data.

## Features

| Area | Implementation |
| --- | --- |
| **Native Android port** | Android application using the Vril Engine, SDL2 and native code |
| **Graphics APIs** | Native Vulkan 1.1 and OpenGL ES 2.0 renderers |
| **Rendering resolution** | Native display resolution by default; optional user-selected 3D render scale |
| **Upscaling** | FSR 1.0, FSR Lite and Arm ASR where supported |
| **Motion blur** | Multiple presets and custom settings, including camera and movement blur |
| **Touch controls** | Movement, camera, firing, aiming, reloading, interaction, jumping, weapon switching, melee, grenades and sprint |
| **Touch-layout editing** | Editable touch layout and dynamic joystick zone/size |
| **Menus** | Redesigned touch-oriented main, pause, map selection, cooperative, lobby, settings, character and credits screens |
| **Settings UI** | Dedicated touch-friendly settings screen with categories, sliders, switches and selection sheets |
| **LAN co-op** | Host and join local games over Wi-Fi or a mobile hotspot; server discovery and direct IP connection |
| **Custom maps** | Import and manage community maps using ZIP archives |
| **Localization** | English, Russian and Ukrainian |
| **Controllers** | SDL gamepad/controller support |
| **Diagnostics** | FPS and performance logging, renderer counters, Vulkan timing diagnostics and benchmark CSV output |
| **Android lifecycle** | Pause/resume handling, input reset, audio management and private game-data storage |

Graphics presets and performance options are configurable features, not guarantees of a particular frame rate.

## Graphics and rendering

### Vulkan 1.1

The port includes a native Vulkan renderer. It uses Vulkan directly rather than translating OpenGL through GL4ES, ANGLE or Zink.

Implemented rendering features include:

- BSP world geometry and static GPU meshes.
- Brush models, animated models and textures.
- Particles, sprites, water and sky.
- Alpha discard and ordered blending.
- Linear, exponential and exponential-squared fog.
- Dynamic and animated lightmap updates.
- Native-resolution menus and HUD with optional scaled 3D rendering.
- Cached pipelines, descriptors and draw state.
- Vulkan resource lifetime management and staging-buffer reuse.

Vulkan is the default graphics API. It is still experimental, and driver compatibility and performance vary between devices. If Vulkan cannot initialize, select GLES2 manually from the launcher.

### OpenGL ES 2.0

The GLES2 renderer remains available as an alternative for devices with problematic Vulkan drivers or better GLES2 performance.

The two renderers share the engine's rendering frontend and game logic, but use separate graphics backends.

### Resolution and image quality

The default 3D rendering resolution is the device's native display resolution.

Users can explicitly select a lower 3D render scale. The interface and HUD remain at native display resolution.

The port does not silently reduce resolution, texture quality, draw distance or other graphics settings to improve an FPS counter.

### Upscaling

Available upscaling options depend on the device and graphics API:

- **FSR 1.0** — spatial upscaling.
- **FSR Lite** — a lightweight Vulkan upscaling path intended for lower-end hardware.
- **Arm ASR** — an optional temporal upscaling implementation based on Arm's FSR 2.2-class technology.

Arm ASR is compiled for **ARM64 (`arm64-v8a`) only**. It is not included in the ARMv7 build.

Upscaling can have a substantial performance cost on some mobile GPUs. It should be benchmarked on the target device rather than assumed to improve performance.

### Motion blur

Motion blur is implemented as an optional rendering effect.

Available modes:

- Off
- Low
- Medium
- High
- Ultra
- Custom

Custom settings include intensity, camera blur, movement blur, sample count, quality and effect resolution.

The effect is disabled by default. The available features depend on the active renderer:

- Vulkan supports camera and movement blur.
- GLES2 supports the camera component; movement blur requires Vulkan.

The settings are available in the dedicated **BLUR** category of the touch settings screen. Unsupported options are marked unavailable.

## Touch interface

The Android port includes a redesigned touch-oriented menu system rather than relying exclusively on the original desktop-style menus.

### Menus

The redesigned interface covers:

- Main menu and pause menu.
- Map selection with a scrollable card grid.
- Cooperative menu and LAN server browser.
- Host lobby and game settings.
- Character bios and credits.
- Key bindings.
- Video, audio, controls, accessibility and advanced settings.

### Settings screen

The settings interface uses a category rail and a scrollable list of large touch-friendly controls.

It includes switches, sliders, selection sheets, contextual descriptions and disabled states for options unavailable on the current device or renderer.

Settings are grouped into:

- Video
- Motion blur
- Audio
- Controls
- Accessibility
- Advanced

### Touch controls and layout editor

The gameplay overlay supports movement, camera input and the main gameplay actions.

The touch-layout editor allows the player to adjust the positions of touch controls. The dynamic joystick also has its own editor for changing its zone and size.

The dynamic joystick configuration is saved between sessions.

## Local multiplayer / LAN co-op

NZPortable Android supports cooperative multiplayer over a local network.

A host can create a game while other players discover it or connect directly by IP address.

**A real three-player local-network session has been tested successfully.** This confirms that the cooperative mode can work beyond the automated UDP transport tests. However, compatibility with every Android device, router and hotspot configuration has not been established.

### How to play

1. Connect the devices to the same Wi-Fi network, or enable a mobile hotspot on the host device.
2. Install the same compatible game-data version on every device.
3. On the host, open **COOPERATIVE → CREATE LAN GAME**.
4. Configure the server name, player slots, difficulty, round and map.
5. Open the LAN lobby.
6. On the other devices, open **COOPERATIVE → FIND LAN GAMES**.
7. Select the host's game. If discovery does not work, use **CONNECT BY IP** and enter the host's local IPv4 address.
8. The host can start the match after players join.

The player nickname and hosted server name are configured separately.

### Networking implementation

The port uses the Vril/Quake UDP networking architecture.

- Local authoritative game server.
- UDP networking on port `26000`.
- LAN server discovery using broadcast packets.
- Direct connection using `IPv4[:port]`.
- Wi-Fi and Android hotspot network handling.
- Support for 2–4 player slots.
- Host lobby with connected-player information.
- No external account, cloud server or internet connection required for local play.

All devices should use compatible game data, maps and `progs.dat`.

### Known LAN limitations

- Automatic reconnection with restoration of player state is not implemented.
- Game-data and map compatibility are not fully negotiated between peers.
- Some hotspot configurations may block peer-to-peer traffic or broadcast discovery.
- Long-session stability and behavior under unreliable network conditions need broader testing.
- A successful three-player session does not guarantee compatibility with every device combination.

More technical details: [LAN multiplayer documentation](docs/LAN_MULTIPLAYER.md).

## Custom maps

Community maps can be imported from ZIP archives.

1. Download a compatible map archive from the [NZ:P Map Releases board](https://github.com/nzp-team/nzportable/discussions/categories/map-releases).
2. Open the Android launcher.
3. Select **Import map (ZIP)**.
4. Choose the archive.
5. Start the game and select the map from the **USER** category.

The launcher also provides **My Maps** for managing and removing imported maps.

Only BSP version 29/30 maps are supported. Imported maps are validated, and stock game files are not overwritten.

See [Custom maps documentation](docs/CUSTOM_MAPS.md).

## Localization

The launcher and game support:

- English
- Russian
- Ukrainian

The language can be changed from the launcher. The selected language applies to both the launcher and the game interface.

See [Localization documentation](docs/LOCALIZATION.md).

## Performance and diagnostics

The port includes several performance-oriented changes:

- Batched geometry and cached rendering state.
- Static BSP GPU buffers.
- Optimized texture uploads.
- Reduced temporary allocations.
- Vulkan descriptor and staging-resource reuse.
- Mali-oriented Vulkan shader paths.
- Optional Vulkan pre-rotation.
- Big.LITTLE-aware thread placement.
- Performance counters and renderer diagnostics.

The project also includes an offscreen renderer benchmark and CSV output for analyzing frame submission, CPU timings and available Vulkan GPU timings.

**Important:** Offscreen benchmark results are not the same as displayed FPS. Host software-renderer performance does not predict performance on a physical Mali GPU.

### Thermal behavior

Android thermal status is monitored. Critical and emergency thermal states can apply FPS safety limits.

The port does not automatically lower world resolution or graphics quality as a thermal-management measure.

### Comparing renderers

When comparing GLES2 and Vulkan, use:

- The same device.
- The same map and camera position.
- The same resolution and graphics settings.
- Similar device temperature.
- The same gameplay or recorded demo.

Do not use a single FPS reading as proof that one renderer is universally faster.

See [Mobile performance and co-op](docs/MOBILE_PERFORMANCE_AND_COOP.md) and [Vulkan documentation](docs/VULKAN_ANDROID.md).

## Build from source

### Requirements

- Python 3.11+
- Git
- JDK 17
- Android SDK platform 35
- Android build-tools 35.0.0
- Android NDK 27.2.12479018
- CMake 3.22.1
- Ninja

Configure `ANDROID_HOME` or `ANDROID_SDK_ROOT` and `JAVA_HOME`.

### Build

```bash
python3 scripts/bootstrap.py
python3 scripts/build_apk.py --abi arm64-v8a
```

To build the ARMv7 version:

```bash
python3 scripts/build_apk.py --abi armeabi-v7a
```

APK outputs are placed under:

```text
build/nzportable-android-<abi>.apk
```

Install a locally built APK:

```bash
adb install -r build/nzportable-android-arm64-v8a.apk
```

The standard CI build expects the user to import game data on first launch. A local developer build can optionally include pinned test data:

```bash
python3 scripts/bootstrap.py --with-data
```

If the upstream nightly archive changes, its recorded checksum must be reviewed rather than bypassed.

Android Studio can also open the `android/` project after bootstrap.

## Testing

The GitHub Actions [Android APK workflow](.github/workflows/android.yml) runs automated tests and builds both supported Android ABIs.

On a Linux host with the required Mesa/EGL/GLES dependencies:

```bash
sh tests/run_host_tests.sh
sh tests/run_vulkan_tests.sh
```

The test suite includes:

- GLES/EGL rendering tests.
- Vulkan validation and rendering tests.
- Fog, blending and texture tests.
- Touch menu layout and interaction tests.
- Touch settings integration tests.
- LAN endpoint parsing and UDP transport tests.
- Game-data ZIP validation and installer tests.
- APK packaging and ABI checks.

Automated host tests do not replace testing on physical Android hardware.

For device diagnostics on Windows with ADB:

```powershell
powershell -File scripts/profile-a51.ps1 -Seconds 1800
```

## Known limitations and outstanding work

The project is experimental. Areas that still need broader qualification include:

- Vulkan driver compatibility across different Android GPUs.
- Performance and power consumption on physical devices.
- Sustained thermal behavior during long sessions.
- Visual parity across all maps and effects.
- Touch layout comfort and UI scaling across different screen sizes.
- LAN interoperability across different routers and hotspot implementations.
- Long-session multiplayer stability.
- Controller compatibility across different Android devices.

A feature being implemented or passing a host-side test does not automatically mean it has been qualified on every Android device.

## Documentation

- [Android implementation](docs/ANDROID_PORT.md)
- [Vulkan renderer](docs/VULKAN_ANDROID.md)
- [LAN multiplayer](docs/LAN_MULTIPLAYER.md)
- [Touch menus and settings](docs/TOUCH_MENU.md)
- [Custom maps](docs/CUSTOM_MAPS.md)
- [Localization](docs/LOCALIZATION.md)
- [Mobile performance and co-op](docs/MOBILE_PERFORMANCE_AND_COOP.md)

## Upstream, credits and license

NZPortable Android is an **unofficial experimental port**.

Original NZ:P, Vril Engine, Quake-derived code and third-party components belong to their respective authors.

Upstream projects:

- [NZPortable](https://github.com/nzp-team/nzportable)
- [Vril Engine](https://github.com/nzp-team/vril-engine)
- [FTEQW](https://github.com/nzp-team/fteqw)

Vril source revisions are recorded in [dependencies.lock.json](dependencies.lock.json). Original notices and license files are retained.

The port code is licensed under **GPL-2.0-or-later**. Vendored libraries retain their own licenses. Game data and assets remain subject to their original copyrights and are not relicensed or bundled with the release APK.
