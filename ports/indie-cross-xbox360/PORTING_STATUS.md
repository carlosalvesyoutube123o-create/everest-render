# Porting status and source-to-platform map

## Source audit

The upstream `Project.xml` identifies Indie Cross 1.5.0 as a 1280x720 HaxeFlixel/OpenFL project. It preloads the logical libraries `songs`, `shared`, `bendy`, `sans`, `cup`, `customSkins` and `achievements`, and has a separate hidden-content library.

The current port layer does not compile or execute Haxe. It establishes the native target and documents the interfaces that must be replaced before gameplay can run.

## Required replacements

| Upstream component | Observed dependency | Port work |
|---|---|---|
| `Main.hx` | FlxGame, Lime window, OpenFL stage | Replace desktop lifecycle with a persistent XSDK loop; later host the game-state runtime |
| `Controls.hx` | Flixel keyboard/gamepad actions | Map XSDK controller state to Flixel-style pressed/held/released events |
| `Paths.hx` | OpenFL logical asset libraries | Use `icx360_asset_resolve` and preserve the original library/path identity |
| `SoundSystem.hx` | OpenFL Sound, SoundChannel, SoundTransform | Decode OGG and implement playback position, looping, volume and pause over XSDK audio |
| `GPUFunctions.hx` | OpenFL Context3D textures and BitmapData | Convert PNG to ICXR, upload Xenos textures and draw textured quads; smooth alpha blending, sprite batching and cache disposal remain |
| `VideoHandler.hx` | VLC MP4 playback and Flixel callbacks | Implement a supported video path or a faithful frame-sequence fallback |
| `SpecsDetector.hx` | Windows API, Linux procfs, OpenFL capabilities | Replace PC hardware checks with target capability checks |
| Discord / LuaJIT / systools | Native desktop integrations | Audit call sites and replace, isolate or disable only where gameplay does not depend on them |

## Milestones

- [x] Native XSDK title entry point and 720p presentation loop.
- [x] Four-lane input normalization with edge detection.
- [x] Logical asset-library path mapping and path traversal rejection.
- [x] Host-side unit tests for input and asset path handling.
- [x] PNG conversion to RGBA and Xenos texture upload loader.
- [x] Textured quad renderer, texture sampling and binary alpha cutout.
- [ ] Smooth alpha blending, sprite batching, camera and clipping.
- [ ] OGG decode, 48 kHz mixer, voices/music synchronization and beat clock.
- [ ] XML atlas and animation parsing.
- [ ] Haxe gameplay/runtime bridge or native gameplay implementation.
- [ ] Menus, song selection, chart parsing, scoring and character states.
- [ ] Video/cutscene compatibility.
- [ ] Full game integration and hardware validation.

## Critical technical constraint

A native C XEX does not run the upstream Haxe code by itself. OpenFL/Lime do not list Xbox 360 as an official target. The port therefore needs either a substantial Haxe/hxcpp/Lime runtime port or a reimplementation of the game-facing Flixel systems. This repository intentionally does not claim that the current scaffold is playable.
