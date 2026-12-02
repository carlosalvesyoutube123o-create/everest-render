# Porting status — Indie Cross Xbox 360

## Project truth

This is a native C/XSDK reimplementation scaffold. It does not run the original Haxe/OpenFL code. A successful XEX build is not a complete game port. No actual Xbox 360 gameplay validation has yet been recorded.

## Implemented in the current branch

- [x] Native XSDK entry point and presentation loop.
- [x] Four-lane controller input with pressed/held/released state.
- [x] Logical asset path mapping and path traversal rejection.
- [x] PNG-to-ICXR conversion, texture upload and textured-quad renderer.
- [x] Sparrow/Adobe Animate atlas parsing and basic prefix animation.
- [x] FNF/Psych chart JSON parsing, four player lanes, sustain lengths and sorting.
- [x] Rhythm judgement core, score, combo, misses, accuracy and pause/reset.
- [x] Basic OGG/Vorbis decoding, PCM mixing and XSDK audio adapter.
- [x] Song loading and explicit song catalog manifest.
- [x] Source-driven catalog generator for recognized chart difficulties, including unsuffixed base charts.
- [x] Host tests for the generated catalog; all-difficulty source importer validation is wired into intake (full run pending).
- [x] Basic four-lane gameplay visualization and HUD.
- [x] Basic health meter, provisional health changes, Hurt Note penalty and game-over/retry state.
- [x] Host tests for core input, assets, charts, rhythm, audio, atlas and session behavior.

## Partially implemented / not faithful yet

- [ ] Full original note-type and event behavior; only selected metadata and a basic Hurt Note penalty are represented.
- [ ] Exact original health, scoring, judgement, miss and sustain rules across all songs.
- [ ] Complete character definitions, offsets, animation state machines, opponent/player choreography and death/idle transitions.
- [ ] Multiple characters on screen, stage layers, parallax, camera movement, zoom and scripted camera events.
- [ ] Complete visual effects, shaders, note splashes, lighting, filters and transitions.
- [ ] Full menu, story/week selection, difficulty selection, freeplay, options, credits, unlocks and save data.
- [ ] Dialogue, intros, outros, cutscenes and video playback.
- [ ] Song-specific boss encounters, attacks, dodges, parries, souls, hazards and other special mechanics.
- [ ] Full original chart/event/script coverage and version-by-version content audit.
- [ ] Memory, streaming, loading-time and frame-rate optimization for Xbox 360.
- [ ] Controller mapping and audio timing validated on hardware.

## Required before calling the port complete

- [ ] Confirm the exact original Indie Cross version/build being ported.
- [ ] Audit all songs, charts, events, scripts and assets from that version.
- [ ] Map every source gameplay state and mechanic to an Xbox 360 implementation.
- [ ] Integrate authorized original assets without publishing them as a separate redistributable bundle.
- [ ] Implement and test all songs, stages, characters, menus, cutscenes and boss mechanics.
- [ ] Run automated regression tests and target builds after each subsystem.
- [ ] Test the complete game on real Xbox 360 hardware.
- [ ] Verify no missing assets, crashes, audio drift, input issues or progression blockers.
- [ ] Produce a release artifact only after the complete acceptance checklist passes.

## Important

The original project is Haxe/OpenFL/Flixel-based; this port is a native replacement runtime. Porting means reimplementing behavior, not simply compiling the original project as an XEX. The current branch is a foundation and must not be described as a finished or fully playable port.
