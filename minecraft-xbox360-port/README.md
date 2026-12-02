# Minecraft Bedrock Android → Xbox 360 — Port Scaffold

**Status: engineering scaffold only; not a Minecraft port and not a playable game.**

This folder establishes a clean-room Xbox 360 title target using the public [xenosworks/xsdk](https://github.com/xenosworks/xsdk). It does not contain Minecraft engine code or a compiled game binary.

## Verified input inspection

The supplied `Minecraft_Final - v1.26.52.3[64Bits]_Tekmods.com.zip.001` archive yielded an APK at:

`Minecraft_Final - v1.26.52.3[64Bits]_Tekmods.com.apk`

Direct inspection of that APK confirmed:

- Size: 703,153,956 bytes.
- ZIP integrity: passed; 12,735 entries.
- Ten native libraries, all located under `lib/arm64-v8a/`.
- Main engine: `lib/arm64-v8a/libminecraftpe.so`, 328,419,680 bytes.
- ELF header of the main engine: ELF64, little-endian, AArch64.
- The engine dynamically depends on Android EGL/OpenGL ES and Android system libraries, plus FMOD, PlayFab, HTTP client and MAE SDK libraries.
- Asset groups include resource packs, behavior packs, GUI, renderer materials and shaders.

See [analysis/APK_INSPECTION.md](analysis/APK_INSPECTION.md) for the detailed inventory. The archive filename labels the package as version 1.26.52.3; that version has not yet been independently confirmed from decoded manifest metadata.

## Why a direct conversion is not available

The main game engine is a precompiled ARM64 Android shared library. Xbox 360 uses the PowerPC Xenon CPU, Xenos GPU and Xbox-specific runtime services. The Android engine's binary and system dependencies cannot be converted by renaming or wrapping the APK.

A real port requires a source-level port with appropriate rights, or a clean-room replacement of the engine and platform services. This includes rendering, input, audio, filesystem, threading, memory management, world storage and game systems.

## Current deliverables

- `src/main.c`, `cube.vert`, `cube.frag` and `CMakeLists.txt`: an original 5×5 voxel landscape with a raised centre, exposed-face mesh generation (hidden internal faces omitted), textured block faces, depth testing and controller-controlled rotation. The Xenos setup and rendering loop are adapted from the upstream xsdk MIT-licensed `samples/cube` example; see `THIRD_PARTY_NOTICES.md`. It is an early sandbox prototype, not Minecraft, and has not yet been compiled or tested on console hardware.
- `analysis/APK_INSPECTION.md`: verified APK structure and native dependency report.
- `analysis/PORTING_BOUNDARIES.md`: maps each observed Android dependency to the Xbox-side engineering work and test gates.
- `tools/inspect_apk.py`: repeatable standard-library ZIP/ELF inspection script.
- `ROADMAP.md`: staged port plan and acceptance criteria.

## Build requirements

Follow the upstream xsdk guide:

1. Linux PC or Windows 10/11 with WSL2 and Debian.
2. RGH/JTAG Xbox 360 capable of launching unsigned homebrew `.xex` titles.
3. Build the xsdk PowerPC toolchain and xsdk itself as described in [xsdk Getting Started](https://github.com/xenosworks/xsdk/blob/main/docs/GETTING_STARTED.md).
4. Build the xsdk libraries and tools, then configure and build this folder:

```sh
cmake -S minecraft-xbox360-port -B minecraft-xbox360-port/build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$HOME/xsdk/cmake/xsdk.cmake" \
  -DXSDK_TOOLCHAIN="$HOME/xsdk-gcc" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build minecraft-xbox360-port/build
```

The expected output is `build/minecraft_port_probe.xex`. The GitHub Actions workflow attempts this build on pushes to the project branch; a successful CI run still would not prove the title works on a physical console. No compiled XEX is currently included in this repository.

## Important honesty note

The project is not complete. No playable Minecraft Xbox 360 build exists yet. A release must not be described as playable until it has been compiled and tested on actual hardware.
