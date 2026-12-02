# Porting status and source-to-platform map

## Source audit

The upstream project is a HaxeFlixel/OpenFL game. This native C port is a replacement runtime layer, not an execution environment for the original Haxe bytecode. Original assets and chart formats are being adapted incrementally.

## Implemented

- [x] Native XSDK title entry point and 720p presentation loop.
- [x] Four-lane controller input with pressed/held/released state.
- [x] Logical asset-library path mapping and path traversal rejection.
- [x] Host tests for input, assets, charts, rhythm, audio, atlas and session behavior.
- [x] PNG-to-ICXR conversion, texture upload and textured-quad sprite renderer.
- [x] Sparrow/Adobe Animate atlas parsing, trim metadata and prefix animation.
- [x] Four-lane rhythm core with timing judgements, score, combo, misses and sustain handling.
- [x] Six-channel 48 kHz PCM mixer and XSDK audio queue adapter.
- [x] Incremental OGG/Vorbis decoding, bounded PCM rings and song streaming controller.
- [x] Original FNF-style JSON chart importer.
- [x] Session state controller for ready, playing, paused, results and restart.
- [x] Main-loop wiring for configured chart/audio paths, session input, audio device pumping and shutdown.
- [x] Basic four-lane gameplay visualization: lane columns, receptors, falling notes and sustain bars using the Xenos textured-quad renderer.
- [x] Audio producer and consumer are called serially on the main thread to respect the current non-thread-safe PCM ring contract.
- [x] CMake cache settings to select chart, instrumental and optional vocal files without editing source.

## Configure a song

Provide paths relative to the selected logical asset library when configuring CMake. Example:

```sh
cmake -S ports/indie-cross-xbox360 -B build \
  -DICX360_CHART_LIBRARY=preload \
  -DICX360_CHART_PATH=data/tutorial/tutorial.json \
  -DICX360_AUDIO_LIBRARY=preload \
  -DICX360_INST_PATH=songs/tutorial/Inst.ogg \
  -DICX360_VOICES_PATH=songs/tutorial/Voices.ogg
```

The corresponding files must be staged under `game:\\assets\\` for the `preload` library. Omit `ICX360_VOICES_PATH` if the song has no vocal track. The example paths are a configuration example, not confirmation that those files exist in a particular build.

## Still missing / not verified

- [ ] Song-selection UI and discovery of exact song/chart/audio naming conventions across Indie Cross versions.
- [ ] Character definitions, character animation integration, rendered menus and gameplay HUD text.
- [ ] Sprite batching, camera and clipping.
- [ ] Special Indie Cross mechanics, note types and boss-specific gameplay.
- [ ] Video/cutscene compatibility.
- [ ] Full visual/gameplay integration with original game states.
- [ ] Target compilation against the selected XSDK toolchain and verification of all Xenos shader/API calls.
- [ ] Build and launch a .xex on an actual Xbox 360; no hardware test has been performed.

## Critical technical constraint

A native C XEX does not run the upstream Haxe code by itself. OpenFL/Lime do not provide an official Xbox 360 target. The port still needs substantial reimplementation of the game-facing Flixel systems. The current executable remains a runtime scaffold, not a complete playable Indie Cross port.
