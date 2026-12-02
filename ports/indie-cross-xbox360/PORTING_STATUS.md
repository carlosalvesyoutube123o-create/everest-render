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
- [x] Session state controller for ready, playing, paused, results and restart, including audio stop at chart completion.
- [x] Pause and results overlays with resume, retry and catalog-return prompts.
- [x] Main-loop wiring for configured chart/audio paths, session input, audio device pumping and shutdown.
- [x] Basic four-lane gameplay visualization: lane columns, receptors, falling notes and sustain bars using the Xenos textured-quad renderer.
- [x] Optional character atlas loader with bounded Sparrow XML reads, ICXR texture upload, prefix animations, and four-direction sing animation hooks.
- [x] Bitmap HUD rendering for score, combo, misses, accuracy and latest judgement using the existing textured-rectangle renderer.
- [x] Audio producer and consumer are called serially on the main thread to respect the current non-thread-safe PCM ring contract.
- [x] CMake cache settings to select chart, instrumental and optional vocal files without editing source.
- [x] Validated song catalog manifest parser and D-pad song-selection screen with dynamic chart/OGG loading.

## Configure an optional character atlas

Convert the character atlas PNG to .icxrgba with tools/png_to_icxr.py, then stage the XML and converted texture under the selected logical asset library. Example CMake settings (filenames are placeholders and must match the actual game archive):

```sh
cmake -S ports/indie-cross-xbox360 -B build \
  -DICX360_CHARACTER_LIBRARY=preload \
  -DICX360_CHARACTER_XML=characters/BF.xml \
  -DICX360_CHARACTER_TEXTURE=characters/BF.icxrgba \
  -DICX360_CHARACTER_ANIMATION=idle
```

The runtime tries singLEFT, singDOWN, singUP, and singRIGHT when a lane is pressed; if an animation prefix is absent, it falls back to the configured idle prefix. Character rendering is optional.

## Configure the song-selection menu

Create `data/songs.txt` in the selected asset library. Each non-comment line has four pipe-separated fields: display name, chart JSON path, instrumental OGG path, and optional vocals OGG path. Example:

```text
Tutorial|data/tutorial/tutorial.json|songs/tutorial/Inst.ogg|songs/tutorial/Voices.ogg
No Vocals|data/no-vocals/no-vocals.json|songs/no-vocals/Inst.ogg|
```

Configure with `-DICX360_CATALOG_LIBRARY=preload -DICX360_CATALOG_PATH=data/songs.txt`. The menu uses D-pad up/down or left/right to select, A to load and start, and Back to exit. After a song reaches results, B returns to the catalog. All paths are relative to the chosen logical asset library.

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

- [ ] Automatic discovery of song/chart/audio naming conventions across Indie Cross versions; the current selector uses an explicit manifest.
- [ ] Multiple character definitions/positions, character-specific offsets and full original character state logic; rendered menus and full original gameplay HUD behavior.
- [ ] Sprite batching, camera and clipping.
- [ ] Special Indie Cross mechanics, note types and boss-specific gameplay.
- [ ] Video/cutscene compatibility.
- [ ] Full visual/gameplay integration with original game states.
- [ ] Target compilation against the selected XSDK toolchain and verification of all Xenos shader/API calls.
- [ ] Build and launch a .xex on an actual Xbox 360; no hardware test has been performed.

## Critical technical constraint

A native C XEX does not run the upstream Haxe code by itself. OpenFL/Lime do not provide an official Xbox 360 target. The port still needs substantial reimplementation of the game-facing Flixel systems. The current executable remains a runtime scaffold, not a complete playable Indie Cross port.


## Chart note-type support (incremental)
- The JSON importer now preserves three common Psych/FNF note-type tags: `Hurt Note`, `Alt Animation`, and `No Animation`.
- `Hurt Note` is handled as a penalty when hit: it registers a miss, breaks combo, and does not award hit score.
- Alt Animation and No Animation metadata are preserved for future character-animation routing; visual behavior is not wired yet.
- This is not a complete implementation of Indie Cross-specific hazards or boss mechanics. Those require the original chart/event data and per-song scripting.
