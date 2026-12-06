# Porting status — Indie Cross Xbox 360

## Project truth

This is a native C/XSDK reimplementation scaffold. It does not run the original Haxe/OpenFL code. A successful XEX build is not a complete game port. No actual Xbox 360 gameplay validation has yet been recorded.

## Source intake completed

- [x] Reconstructed and validated the user's 36-part original archive.
- [x] Located the original game asset tree.
- [x] Validated all 47 discovered original chart JSON files with the Xbox 360 importer (19 song folders; the 19 hard charts were also checked explicitly).
- [x] Generated the song/difficulty inventory.
- [x] Converted and staged the asset pack for the native runtime (4,678,912,429 staged bytes across 875 files).
- [x] Split the staged pack into three downloadable artifacts, each below 512 MB.
- [x] Uploaded the three asset-pack parts and the source report/inventory artifact.

Latest successful intake run: https://github.com/carlosalvesyoutube123o-create/everest-render/actions/runs/46987607916

The artifacts are temporary GitHub Actions artifacts and expire on 2026-12-16. They are staged source outputs, not an installed Xbox 360 game package. The XEX workflow now has a candidate/release packaging path that downloads these assets and combines them with the executable; that package has not yet been built or tested on-console.

## Implemented in the current branch

- [x] Native XSDK entry point and presentation loop.
- [x] Four-lane controller input with pressed/held/released state.
- [x] Logical asset path mapping and path traversal rejection.
- [x] PNG-to-ICXR conversion, texture upload and textured-quad renderer.
- [x] Sparrow/Adobe Animate atlas parsing and basic prefix animation.
- [x] FNF/Psych chart JSON parsing, four lanes, sustain lengths, sorting, and source ownership retention for player, opponent and player-three notes.
- [x] Preserve source chart player IDs, stage ID, note style and scroll-speed metadata; chart scroll speed drives note travel rate.
- [x] Configurable directional animation prefixes for player, opponent and third-character atlases, including alternate player animations.
- [x] Default player slot uses the verified original BoyFriend_DA atlas and its source idle/left/down/up/right animation prefixes.
- [x] Player chart IDs select the matching Boyfriend atlas for the default, winter, Sans-week and nightmare-Cuphead variants.
- [x] Rhythm judgement emits miss events; the player character plays the matching source miss animation for missed notes and Hurt Notes.
- [x] Asset packer limits oversized ICXR/PNG textures to 4096 pixels per side and scales Sparrow atlas frame geometry with the resized texture; the latest full intake resized 47 textures and repaired all 20 mismatched atlas image paths found in the source audit.
- [x] Song catalog contains all 47 discovered chart variants with real line breaks, accurate difficulty labels and difficulty-specific audio when supplied.
- [x] Menu navigation advances once per D-pad/stick press instead of repeating continuously while held.
- [x] XEX workflow can assemble the executable and staged assets into one distributable package; candidate build and console validation remain pending.
- [x] Package validator checks every manifest file, all catalog chart/audio paths, ICXR headers/dimensions and the XEX before upload.
- [x] Host CI syntax-compiles the Xbox runtime entry point against minimal XSDK declarations, in addition to running platform-independent tests.
- [x] Opponent/player-three notes remain in the visible timeline through the full judgement window, then resolve on the song clock without creating local-player misses or score.
- [x] Rhythm judgement core, score, combo, misses, accuracy and pause/reset.
- [x] Basic OGG/Vorbis decoding, PCM mixing and XSDK audio adapter.
- [x] Song loading and explicit song catalog manifest.
- [x] Source-driven catalog generator for all 47 discovered chart variants, including unsuffixed base charts and difficulty-specific audio fallback (for example, Last Reel Easy).
- [x] Host tests for the generated catalog and source chart importer, including preservation of all 14 Indie Cross source note IDs for data_jump 8 and 12.
- [x] Basic four-lane gameplay visualization and HUD, including transient judgement popups that expire after 700 ms and fade during the final 200 ms.
- [x] First-pass source-note visual palette: blue/orange bones, ink, death/tunnel hazards, parry, Tricky, flash and Devil fire now have distinct colors/markers in the note field; gameplay effects remain tracked separately.
- [x] Special-note visuals now follow the effective mechanic setting: orange bones, parry and bounce variants render as ordinary lane notes when mechanics are disabled outside Nightmare songs. Special-note types that the source removes in that mode are now hidden instead of appearing as nonfunctional ghost notes.
- [x] Basic health meter, provisional health changes, Hurt Note penalty and game-over/retry state.
- [x] Host tests for core input, assets, charts, rhythm, audio, atlas and session behavior.

- [x] Chart timeline: per-section changeBPM tempo map, beat position across tempo changes, Psych `events` import (sorted, bounded) and "Change Scroll Speed" tweening drive note travel speed. Camera zoom/bump events and scripted dodge events are also consumed from the song timeline; all remain hardware-unverified.

- [x] Note rules ported from the public Indie Cross 1.5.0 source (Note.hx / PlayState.hx), with health converted to the 0..1000 scale: 166/135/90/45 ms windows including the "shit" rating (-300, -0.2 health, combo restarts at 1), narrow 33 ms windows for blue/ink/death/flash/tunnel/fire notes, wider orange window; late normal notes (0,6,8,11) cost -0.16 health; avoid-notes (1,4,9,11 on contact) cost -0.8 (lethal in mechanic mode 0); orange (2,12) late = big hit; Devil fire contact -0.4; ink notes build a 5-step counter (6th hit inside 3.2 s kills) and mute vocals until the next normal hit; parry hits fill the single Cuphead attack slot; Technicolor Tussle, Knockout and Devil's Gambit gain 1.75 card meter per sick (115 sicks fill the 200-point slot), with meter reset on use; late flash notes trigger the flash sequence with no miss; mechanic mode 2 removes or normalises special notes outside Nightmare songs. The mechanic-mode score multiplier is now applied when recording saved results; full parity across every results path still needs validation.

- [x] Gameplay camera: song-clock beat bumps (every 4 beats across tempo changes) and "Add Camera Zoom"/"Set Camera Zoom" events drive a decaying zoom; the HUD zoom currently scales the note field. Character/stage layer zoom remains pending.

- [x] Static stage background layers: source-mapped first-pass backgrounds for Cuphead field (including Knockout), Sans hall (including Burning in Hell), selected Bendy factory songs, Devil Hall, Papyrus and the default stage. Texture dimensions are read from ICXR headers and stage textures are released on song exit. Animated Nightmare Run layers, full parallax motion, stage actors, lighting and scripted transitions remain unimplemented.

- [x] Battle state (`icx360_battle`): Bendy ink level/overlay with temporary vocals muting, Cuphead card meter and parry flash, flash-note sequence on miss, Devil-fire burn and hazard feedback. Spending a charged Cuphead card now restores sustain healing and triggers the source `hit`/`hit-alt` opponent reaction when that animation exists. Generic scripted dodge prompts and RB input are wired; Cuphead bullet/projectile visuals, Sans bone-attack visuals, Bendy actors and Devil attack patterns remain unimplemented.

- [x] Verified on the host (2026-12-03/04): the current importer, including the new timeline/event parser, accepted all 47 chart JSON files taken from the user's 36-part archive (`validate_all_source_charts.py`). The archive is a compiled Windows build (assets + one `modchart.lua`, no Haxe), so per-song boss logic must come from the public upstream source (brightfyregit/Indie-Cross-Public, 1.5.0), whose `PlayState.hx` is ~12.8k lines and is not yet ported.

- [x] Scripted events: `tools/extract_scripts.py` extracts 132 per-song step events (11 songs, plus Devil's Gambit's 48-beat hadoken) for dodge attacks, camera zoom punches, bump rate and dodge-HUD visibility. They are merged into the song timeline with tempo-aware step conversion. The session dispatches `Dodge`/`Dodge HUD` events against the song clock, maps RB to dodge input and renders generic prompts; hidden HUD remains playable. Dodge rules include Sans/orange/Sammy/Cuphead press windows, blue no-press penalty, chaser, hadoken, roundabout, lethal/disabled modes and Mugman-specific lethality. Host-tested; hardware-unverified. Hall-stage karma buffer ported. NOT ported: character/stage animations, tweens and shader effects in those scripts, Cuphead bullets/projectile visuals, Sans bone-attack visuals, striker/piper attack actors (`bfAttack`), roundabout→rb_back chaining (depends on animation length), and all other songs' non-dodge scripts.

- [x] Progression and saving (`icx360_save`): per-song/difficulty best score and best combo tier (MFC/GFC/FC/SDCB), weeks beaten (and on hard), freeplay locks, secret-character unlocks (`checkHiddenChars` rules) and the mechanic mode, in a versioned CRC-32 profile written atomically. Recorded on the results screen from the live rhythm state. The profile path (`game:\\icx360_profile.sav`) is unverified on hardware; the song-select screen now shows the best score and combo rank (CLEAR/SDCB/FC/GFC/MFC) per song and difficulty, loaded from the profile at startup; locks are still not displayed.

- [x] Sustain heal ticks: each held sustain piece heals +0.015 source health (7.5 milli, sub-milli remainder carried) as in `goodNoteHit()`. Retry/reset now restores the source default `canheal=true`, preventing a prior attempt's scripted `Set Healing 0` from leaking into the next attempt. The active tick interval is refreshed from the tempo map at the end of each audio-clock update, so BPM changes also affect sustains already in progress. `hold_heal_disabled` mirrors the source `canheal` flag; extracted per-song `Set Healing` events now toggle it on the song clock for Devil's Gambit and Knockout. Host-tested; hardware-unverified.

- [x] Reused player atlases now re-enter their configured looping idle animation at each song start, preventing the previous song's final sing/miss pose from carrying into the next track; the character clock is resynchronized to the new song clock. Hit/miss animation fallbacks also use the configured idle prefix instead of assuming the default Boyfriend atlas. Reused opponent and third-character atlases likewise reset to their configured idle at each new song. Host/XEX build validation pending.

## Partially implemented / not faithful yet

- [ ] Full source parity for every special note and event; source note IDs 0–13 are preserved and several effects are implemented, but the remaining per-song and encounter-specific behavior is not complete.
- [x] Runtime support for independently configured opponent and player-three atlases; their chart notes dispatch lane singing animations on the source song clock when those atlases are configured.
- [x] Explicit chart opponent IDs select verified Sans, Cuphead, Nightmare Cuphead, Sammy and Bendy atlases with source directional prefixes; Papyrus is loaded with its source idle animation.
- [ ] Exact opponent/player-three choreography, offsets, separate receptor/presentation lanes and song-specific animation state machines.
- [ ] Exact original health, scoring, judgement, miss and sustain rules across all songs; core hit windows, rating/health changes, hold healing, special-note penalties and mapped healing toggles are implemented, but complete source parity remains unverified.
- [ ] Complete character definitions, offsets, animation state machines, opponent/player choreography and death/idle transitions.
- [ ] Multiple characters on screen, stage layers, parallax, camera movement, zoom and scripted camera events.
- [ ] Complete visual effects, shaders, note splashes, lighting, filters and transitions.
- [ ] Full menu, story/week selection, difficulty selection, freeplay, options, credits, unlocks and save data.
- [ ] Dialogue, intros, outros, cutscenes and video playback.
- [ ] Song-specific boss encounters, attacks, dodges, parries, souls, hazards and other special mechanics; Cuphead card attack reaction and per-song healing restrictions are now partially ported.
- [ ] Full original chart/event/script coverage and version-by-version content audit.
- [ ] Memory, streaming, loading-time and frame-rate optimization for Xbox 360.
- [ ] Controller mapping and audio timing validated on hardware.

## Required before calling the port complete

- [ ] Confirm the exact original Indie Cross version/build being ported.
- [ ] Audit every source chart's events, scripts and asset dependencies, plus all characters, stages, menus, dialogue, cutscenes, sound and music.
- [ ] Map every source gameplay state and mechanic to an Xbox 360 implementation.
- [ ] Integrate the staged source assets into the runtime package and verify every referenced file.
- [ ] Implement and test all songs, stages, characters, menus, cutscenes and boss mechanics.
- [ ] Run automated regression tests and target builds after each subsystem.
- [ ] Test the complete game on real Xbox 360 hardware.
- [ ] Verify no missing assets, crashes, audio drift, input issues or progression blockers.
- [ ] Produce a release artifact only after the complete acceptance checklist passes.

## Important

The original project is Haxe/OpenFL/Flixel-based; this port is a native replacement runtime. Porting means reimplementing behavior, not simply compiling the original project as an XEX. The current branch is a foundation and must not be described as a finished or fully playable port.

- [x] Chart scroll-speed parsing rejects malformed/non-finite multipliers and safely handles invalid tween durations.
- [x] Timeline step-to-millisecond conversion now saturates at `UINT32_MAX` for extreme chart step counts instead of performing an out-of-range floating-point-to-integer conversion; host regression coverage added. Hardware-unverified.
- [x] Audio mixer now converts non-finite mixed samples to silence before device output; regression tests cover NaN and infinity in decoded PCM. Hardware-unverified.


- [x] Results transition now waits for the instrumental outro and, when present, the vocals stream to reach EOF and for their decoded PCM rings to drain. Previously the game stopped both voices as soon as the final player note was consumed, cutting off song endings; a host regression test covers this transition. Hardware audio timing remains unverified.


- [x] Chart import now rejects encoded Indie Cross note IDs outside the verified source range 0–13 instead of silently treating unknown mechanics as standard notes. Added a malformed-chart regression test; all known source IDs remain covered by the existing 0–13 import test.


- [x] Sustain notes now drop before awarding healing ticks when the required lane is released during an update, preventing a release frame from granting free hold healing. Added a regression test for this edge case.
