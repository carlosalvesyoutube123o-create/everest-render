# APK inspection — verified results

Inspection date: 2026-12-01  
Input APK: `Minecraft_Final - v1.26.52.3[64Bits]_Tekmods.com.apk`  
APK size: 703,153,956 bytes

## Integrity and package structure

- ZIP directory opened successfully.
- ZIP CRC test: passed (`ZipFile.testzip()` returned no failing entry).
- Entries: 12,735.
- Top-level counts include 12,233 entries under `assets`, 392 under `res`, 10 under `lib`, and six DEX files.
- The archive filename labels this as version 1.26.52.3 (64Bits); the version label has not yet been independently confirmed from decoded Android manifest metadata.

## Native libraries

All ten native library entries are under `lib/arm64-v8a/`. ELF inspection of the main engine and selected supporting libraries reports ELF64, little-endian, machine AArch64.

| Library | Size (bytes) |
|---|---:|
| `libminecraftpe.so` | 328,419,680 |
| `libmaesdk.so` | 7,338,096 |
| `libPlayFabMultiplayer.so` | 4,307,040 |
| `libconscrypt_jni.so` | 2,103,592 |
| `libMCPELIFE.so` | 1,804,424 |
| `libMediaDecoders_Android.so` | 1,517,320 |
| `libc++_shared.so` | 1,253,544 |
| `libfmod.so` | 1,177,976 |
| `libpairipcore.so` | 608,112 |
| `libHttpClient.Android.so` | 335,976 |

## Main engine dynamic dependencies

The ELF dynamic section for `libminecraftpe.so` declares:

- `libGLESv2.so`
- `libPlayFabMultiplayer.so`
- `libEGL.so`
- `libfmod.so`
- `liblog.so`
- `libHttpClient.Android.so`
- `libmaesdk.so`
- `libdl.so`
- `libandroid.so`
- `libc++_shared.so`
- `libm.so`
- `libc.so`

These are Android/Linux ABI dependencies and are not Xbox 360 runtime libraries. This is a major porting boundary, not a list of libraries that can simply be copied to the console.

## Asset inventory

Observed file extension counts across the APK:

| Extension | Count |
|---|---:|
| `.fsb` | 4,763 |
| `.brarchive` | 1,805 |
| `.json` | 1,311 |
| `.nbt` | 1,311 |
| `.png` | 1,241 |
| `.txt` | 1,089 |
| `.lang` | 349 |
| `.xml` | 304 |
| `.bin` | 159 |
| `.fragment` | 53 |
| `.vertex` | 28 |
| `.material` | 19 |
| `.mcstructure` | 15 |

Major asset groups include resource packs (6,649 entries), behavior packs (2,545), GUI (1,211), store (584), subdirectories (492), definitions (340), renderer (241), and shaders (110).

## What this tells us

1. The game engine is a large precompiled AArch64 shared object. The APK does not provide the original engine source code.
2. The engine depends on Android EGL/OpenGL ES and Android system libraries. Those interfaces must be replaced with Xbox 360/Xenos equivalents or a new engine layer.
3. The resource collection is substantial and includes compressed archives and binary renderer materials. Asset formats and licensing/redistribution rights must be checked individually before reuse.
4. A real port is a source-level port or a clean-room engine implementation, not an APK-to-XEX conversion.
5. The current XEX probe scaffold is only a hardware/toolchain bring-up test. It is not Minecraft and has not yet been compiled or tested on a console.

## Next technical milestones

- Decode AndroidManifest.xml and inspect DEX metadata to confirm package identity, SDK requirements, activities, services, permissions, and native loading.
- Identify the exact renderer/shader formats and their conversion requirements.
- Inspect audio bank formats and FMOD usage.
- Map world save formats and storage assumptions.
- Establish a legally usable source/asset baseline.
- Implement a small Xbox 360 native renderer and resource loader, then validate on hardware before expanding scope.
