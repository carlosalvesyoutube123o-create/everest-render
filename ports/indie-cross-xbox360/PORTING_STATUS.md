# Porting status and source-to-platform map

## Source audit

The upstream `Project.xml` identifies Indie Cross 1.5.0 as a 1280x720 HaxeFlixel/OpenFL project. Its assets include Adobe Animate/Sparrow-style `TextureAtlas` XML files with `SubTexture` entries and optional trimmed-frame offsets.

The current port layer does not compile or execute Haxe. It establishes the native target and documents the interfaces that must be replaced before gameplay can run.

## Required replacements

| Upstream component | Observed dependency | Port work |
|---|---|---|
| `Main.hx` | FlxGame, Lime window, OpenFL stage | Replace desktop lifecycle with a persistent XSDK loop; later host the game-state runtime |
| `Controls.hx` | Flixel keyboard/gamepad actions | Map XSDK controller state to Flixel-style pressed/held/released events |
| `Paths.hx` | OpenFL logical asset libraries | Use `icx360_asset_resolve` and preserve the original library/path identity |
| `SoundSystem.hx` | OpenFL Sound, SoundChannel, SoundTransform | Decode OGG and implement playback position, looping, volume and pause over XSDK audio |
| `GPUFunctions.hx` | OpenFL Context3D textures and BitmapData | Convert PNG to ICXR, upload Xenos textures, parse atlas frames and draw textured quads with smooth alpha blending; batching remains |
| `VideoHandler.hx` | VLC MP4 playback and Flixel callbacks | Implement a supported video path or a faithful frame-sequence fallback |
| Discord / LuaJIT / systools | Native desktop integrations | Audit call sites and replace, isolate or disable only where gameplay does not depend on them |

## Milestones

- [x] Native XSDK title entry point and 720p presentation loop.
- [x] Four-lane input normalization with edge detection.
- [x] Logical asset-library path mapping and path traversal rejection.
- [x] Host-side unit tests for input and asset path handling.
- [x] PNG conversion to RGBA and Xenos texture upload loader.
- [x] Recursive original asset staging tool with atlas image-reference rewriting and manifest.
- [x] Textured quad renderer, texture sampling and smooth alpha blending.
- [x] Sparrow/Adobe Animate atlas XML parsing, trimmed-frame metadata and prefix animations.
- [x] Connect atlas UV rectangles and trim offsets to sprite draw calls.
- [x] Smooth alpha blending configured and applied on sprite draw calls.
- [ ] Sprite batching, camera and clipping.
- [x] Four-lane rhythm core: timing windows, judgement, score, combo, misses, accuracy, pause and reset.
- [x] Sustain-note input and runtime handling: held-state tracking, completion scoring and early-release misses.
- [x] Six-channel 48 kHz PCM mixer with multiple voices, resampling, loop/pause/stop, XSDK audio queue adapter and channel-planar output.
- [x] OGG/Vorbis file decoding to stereo PCM and playback through the native mixer.
- [x] Song loader connects chart JSON, instrumental OGG, optional vocal OGG, rhythm state and audio-clock timing.
- [x] Incremental OGG/Vorbis decoder API with bounded 1024-frame reads and caller-owned stereo buffers.
- [ ] Wire incremental OGG reads into the live audio mixer/song controller; song loading still uses the legacy full-track path.
- [ ] Song-selection UI and special chart mechanics.
- [x] Original Psych/FNF song JSON chart importer for the player's four lanes.
- [x] Gameplay session state controller for ready, playing, paused, results, restart and return-to-ready flows, including waiting for active sustain notes to resolve.
- [ ] Character definitions, rendered menus, song selection and gameplay presentation.
- [ ] Video/cutscene compatibility.
- [ ] Full game integration and hardware validation.

## Critical technical constraint

A native C XEX does not run the upstream Haxe code by itself. OpenFL/Lime do not list Xbox 360 as an official target. The port therefore needs either a substantial Haxe/hxcpp/Lime runtime port or a reimplementation of the game-facing Flixel systems. This repository intentionally does not claim that the current scaffold is playable.
