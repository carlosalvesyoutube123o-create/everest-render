# Android-to-Xbox 360 porting boundary map

This document translates the inspected APK dependencies into engineering work. It is a planning artifact, not evidence that any subsystem has been ported.

## 1. CPU and executable format

| Android input | Observed format | Xbox 360 requirement | Porting decision |
|---|---|---|---|
| `libminecraftpe.so` | ELF64 AArch64 shared object | Xbox 360 PowerPC/XEX executable | Cannot load as-is; requires source-level rebuild or a replacement engine |
| Supporting `.so` files | Android ARM64 ELF | Xbox 360-compatible libraries | Replace, port from source where licensed, or remove behind an adapter |
| DEX files | Android bytecode | No Android runtime assumed | Inspect for app bootstrap and feature wiring; reimplement required behavior natively |

## 2. Runtime dependency map

| APK dependency | Purpose indicated by name / ABI | Xbox-side work |
|---|---|---|
| `libEGL.so`, `libGLESv2.so` | Android EGL and OpenGL ES entry points | New Xenos graphics backend; translate rendering concepts, not binary calls |
| `libandroid.so`, `liblog.so` | Android platform APIs and logging | Xbox title lifecycle, system services and debug logging |
| `libdl.so`, `libc.so`, `libm.so`, `libc++_shared.so` | Dynamic loading, C runtime, math and C++ runtime | Rebuild against the Xbox toolchain and its supported runtime |
| `libfmod.so` | FMOD audio integration | Verify licensing and platform availability; otherwise implement an audio backend |
| `libPlayFabMultiplayer.so` | PlayFab multiplayer integration | Replace with a supported service or disable/reimplement network features |
| `libHttpClient.Android.so` | Android HTTP client integration | Implement an Xbox-compatible networking adapter if the feature is required |
| `libmaesdk.so` | Vendor SDK integration; exact role not established here | Inspect call sites before deciding whether it can be removed or needs a substitute |
| `libMCPELIFE.so`, `libMediaDecoders_Android.so` | Game/vendor and Android media support | Inspect exported symbols and call sites; replace Android-specific media paths |
| `libconscrypt_jni.so` | Android/JNI cryptography integration | Determine actual use; use a platform-appropriate secure transport/crypto implementation |
| `libpairipcore.so` | Third-party protection/runtime component | Do not attempt to bypass it; use a lawful source/build path and determine whether the component is required |

Names alone do not prove exact behavior. The table is a triage map; exported symbols, imports and DEX call sites must be inspected before implementation decisions.

## 3. Required platform abstraction

A clean engine architecture should keep game logic independent of platform calls:

- **Platform lifecycle:** startup, shutdown, focus, suspend/resume and fatal-error handling.
- **Graphics:** resource creation, textures, buffers, shaders, render targets, synchronization and presentation.
- **Input:** controller discovery, button/axis state, reconnect and navigation.
- **Audio:** device setup, streaming, sound effects, music and focus behavior.
- **Storage:** user profile paths, world save slots, atomic writes, free-space checks and recovery.
- **Concurrency:** threads, synchronization primitives, job scheduling and CPU affinity where supported.
- **Networking:** transport, authentication, matchmaking and service compatibility; unsupported online features must fail clearly rather than hang.
- **Diagnostics:** structured logs, crash context, performance counters and reproducible test output.

No Android header, JNI object, EGL handle or Android filesystem path should leak into the game-logic layer.

## 4. Practical prototype sequence

1. Build and run a minimal xsdk sample to validate the compiler and XEX packaging.
2. Add a controller input test and verify disconnect/reconnect.
3. Add a simple 2D/3D test scene using only documented xsdk graphics interfaces.
4. Add texture loading from a tiny self-created test asset.
5. Add audio and storage tests separately.
6. Create a small original voxel-world prototype and measure memory/frame time on hardware.
7. Only after those tests pass, estimate the cost of a larger clean-room game implementation.

## 5. Definition of done for each adapter

An adapter is not complete merely because it compiles. It must have:

- A documented interface with no Android types exposed.
- A minimal test executable exercising the feature.
- Error handling for unavailable hardware/services.
- A hardware test record (console model/environment, build revision, steps and result).
- A regression test or repeatable manual test procedure.

## 6. Scope and rights

The inspected APK is a binary package, not the engine source. Do not redistribute proprietary executable code or assets without the necessary rights. This scaffold intentionally contains no extracted game assets or proprietary engine binaries. A source-level port requires an authorized source/build path; otherwise the viable engineering route is a clean-room implementation using independently created code and properly licensed assets.
