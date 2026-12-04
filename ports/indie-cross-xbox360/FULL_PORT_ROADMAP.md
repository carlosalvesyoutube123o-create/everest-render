# Full Indie Cross → Xbox 360 port roadmap

The acceptance target is feature parity with one explicitly selected original Indie Cross release. A feature is not complete merely because its code compiles; it needs source-data mapping, tests and console validation.

## Phase 0 — Lock the source version and inventory
- [ ] Record exact game version/build and source revision.
- [x] Inventory the discovered song folders and chart files; all 47 discovered chart JSON files passed the Xbox 360 importer across 19 song folders. Per-file dependency/owner mapping remains open.
- [ ] Inventory every chart event, script, character, animation atlas, stage, menu, dialogue, cutscene, sound and music dependency.
- [ ] Identify third-party dependencies and replace or reimplement unsupported platform APIs.
- [ ] Record content/license boundaries; keep copyrighted game assets separate from the port code.

## Phase 1 — Runtime foundation
- [x] XSDK application loop, controller input and basic renderer.
- [x] Chart/audio/asset foundation and basic song catalog.
- [ ] Robust memory ownership, allocation budgets and asset lifetime management.
- [ ] Asynchronous or incremental asset loading with progress/error UI.
- [ ] Sprite batching, clipping, camera transforms and stable frame pacing.
- [ ] Audio clock synchronization, buffering and long-song stress tests.
- [ ] Save-data abstraction and safe shutdown/recovery.

## Phase 2 — Core rhythm-game parity
- [x] Four-lane note timing, score/combo/miss foundation, sustain representation and basic HUD.
- [ ] Match source judgement windows, score weights, health gains/losses and miss rules.
- [ ] Implement all note kinds and note-specific animations/sounds. The source IDs 0–13 are enumerated and regression-tested for both data_jump encodings, but gameplay effects remain pending.
- [ ] Implement opponent notes and all player/opponent lane ownership rules. Chart ownership (player/opponent/player-three) is preserved and non-player notes are timed without local scoring; separate lanes and character choreography remain pending.
- [x] Implement BPM changes, speed changes and chart-event timeline parsing (including tempo-aware beat/step conversion and scroll-speed tweening); [ ] implement scroll-direction changes and complete event consumers; [ ] validate timing/input latency on real hardware.
- [ ] Implement vocals muting/restore, instrumental sync, pause/resume and restart edge cases.
- [ ] Validate timing and input latency on real hardware.

## Phase 3 — Characters, stages and presentation
- [ ] Complete character definitions, offsets, animation prefixes and state transitions.
- [ ] Support all simultaneous characters and exact choreography.
- [x] Static source-mapped background layers for field, hall, selected factory songs, Devil Hall, Papyrus and the default stage.
- [ ] Animated stage layers, parallax motion, foreground actors and scripted stage changes.
- [ ] Camera follow, zoom, shake and timed camera events.
- [ ] Note splashes, particles, lighting, shaders, filters and transitions.
- [ ] Source-matched HUD, health icons/bars and judgement presentation.

## Phase 4 — Indie Cross-specific content
- [ ] Inventory every boss mechanic from the selected source version.
- [ ] Implement each boss mechanic as a deterministic, testable gameplay state.
- [x] Cuphead card meter: successful sick judgements add the source 1.75 meter on Technicolor Tussle, Knockout and Devil's Gambit; parry fills the slot; using the attack resets it, restores sustain healing and triggers the opponent hit reaction when available. Host regression tests cover threshold, cap and non-Cuphead songs.
- [x] Per-song sustain-healing restrictions: the extracted script table now dispatches `canheal = false` at the original Devil's Gambit and Knockout step events; card use restores healing. Host tests cover timestamp dispatch and event counts.
- [ ] Add special notes, hazards, dodges, parries, souls and encounter-specific rules present in that version.
- [ ] Match boss health, attack timing, animations, sounds and failure/success transitions.
- [ ] Add complete per-song scripting and event dispatch; do not substitute generic behavior for unique encounters. [x] The extracted 120-event script table is injected into each loaded chart timeline; camera zoom/bump events are consumed, and scripted Dodge/Dodge HUD events are dispatched by the session using the song clock and RB input. The remaining character/stage/shader script behavior and complete per-song coverage are still pending.

## Phase 5 — Complete game flow
- [ ] Title screen and transitions.
- [ ] Story/week selection and progression.
- [ ] Freeplay/song selection and difficulty selection.
- [ ] Menus, options, controls and audio settings.
- [ ] Dialogue, intros, outros and cutscenes.
- [ ] Unlocks, achievements if applicable, credits and save persistence.
- [ ] Game over, retry, results and return paths for every mode.

## Phase 6 — Content integration and validation
- [ ] Integrate the staged source asset pack into the runtime layout and validate all referenced paths.
- [x] Validate all 19 discovered original chart files with the Xbox 360 importer.
- [ ] Validate all chart events and script files; [x] the extracted 120-event script table is loaded into chart timelines and existing camera consumers receive scripted zoom/bump events; full event coverage and in-game verification remain pending.
- [ ] Run one automated smoke test per song and one regression test per special mechanic.
- [ ] Compare gameplay, visuals and audio against the source release.
- [ ] Test long sessions, memory pressure, pause/resume, repeated retries and menu navigation.

## Phase 7 — Xbox 360 release gate
- [ ] Clean XEX build from the final commit.
- [ ] Verify all required runtime files are packaged and discoverable.
- [ ] Test startup, menus, all songs, all boss mechanics, cutscenes, audio and save data on actual hardware.
- [ ] Verify stable frame rate, no audio drift, no missing assets and no crashes.
- [ ] Publish an accurate release note and known-issues list.

## Current blockers

1. The repository currently has a native runtime scaffold, not the complete original game logic.
2. The source intake succeeded and staged the discovered assets, but complete version-specific dependency mapping and asset integration remain open.
3. Xbox 360 hardware validation has not been performed.
4. The exact source version must be fixed before claiming parity; different Indie Cross releases can have different content and behavior.

## Definition of done

The port is complete only when every applicable checkbox above is either implemented and validated or explicitly marked not present in the selected source version with evidence. XEX compilation alone does not satisfy this definition.
