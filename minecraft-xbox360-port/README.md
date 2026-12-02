# Minecraft Bedrock Android → Xbox 360 — Port Scaffold

**Status: engineering scaffold only; not a Minecraft port and not a playable game.**

This folder establishes a clean-room Xbox 360 title target using the public, MIT-licensed [xenosworks/xsdk](https://github.com/xenosworks/xsdk). It deliberately does not contain Minecraft code, proprietary assets, extracted game data, or a claim of compatibility.

## Confirmed input

- User-provided archive name: `Minecraft_Final - v1.26.52.3[64Bits]_Tekmods.com.zip.001`
- The archive's ZIP directory was opened successfully and contains one APK entry.
- Previous preliminary inspection identified an ARM64 native library named `libminecraftpe.so`. This has not yet been independently revalidated in this workspace.
- The Android binary is not a PowerPC Xbox 360 executable. It cannot be renamed or repackaged into a working `.xex`.

## Why a direct binary conversion is not available

The Android package contains compiled ARM64 native code and Android platform dependencies. Xbox 360 titles use the PowerPC Xenon CPU, the Xenos GPU, and Xbox-specific kernel/runtime services. A real port requires source-level or clean-room replacement work: platform abstraction, rendering, input, audio, filesystem, threading, memory management, world storage, and a substantial game engine. An APK alone does not provide the original engine source.

## Current deliverable

`src/main.c` and `CMakeLists.txt` form a small **diagnostic title scaffold**. Once built with xsdk, it should open a 720p display, clear it to a solid colour, and exit when Back is pressed. It is only a toolchain bring-up check; it does not load Minecraft or render Minecraft assets.

## Build requirements

Follow the upstream xsdk guide exactly:

1. A Linux PC or Windows 10/11 with WSL2 and Debian.
2. An RGH/JTAG Xbox 360 capable of launching unsigned homebrew `.xex` titles. Retail consoles do not run this unsigned homebrew output.
3. Build the xsdk PowerPC toolchain and xsdk itself as described in [xsdk Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md).
4. Configure and build this folder:

```sh
cmake -S minecraft-xbox360-port -B minecraft-xbox360-port/build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/xsdk/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$HOME/xsdk-gcc" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build minecraft-xbox360-port/build
```

The expected output is `build/minecraft_port_probe.xex`. This is a diagnostic probe, **not Minecraft**. It has not been compiled or tested on hardware in this environment.

## Work still required for an actual game port

- Reinspect the complete APK and enumerate ABI splits, native libraries, asset bundles, manifests, and Android service dependencies.
- Establish the applicable rights/licences for any code and assets intended for reuse.
- Obtain the original engine source or implement a legally clean replacement engine.
- Define a compatibility layer for the Xbox 360 CPU, GPU, audio, input, storage, threading, and memory limits.
- Port or replace the renderer and shader pipeline for Xenos.
- Port world storage and validate save compatibility.
- Build, run on Xenia only as an early smoke check, then test on actual RGH/JTAG hardware.
- Profile memory and frame time; optimize before calling it playable.

## Important honesty note

No `.xex` binary is included in this commit. A source scaffold is not a compiled artifact. The actual port is not complete, and no download should be described as a playable Minecraft build until a real build and hardware test pass.
