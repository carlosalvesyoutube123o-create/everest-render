# Port roadmap and acceptance criteria

This roadmap separates a successful Xbox 360 toolchain test from an actual game port.

## Stage 0 — input reconnaissance

**Status: partially complete.**

- [x] Validate APK ZIP integrity.
- [x] Count package entries and classify major asset groups.
- [x] Identify native libraries and verify AArch64 ELF metadata.
- [x] Record the engine's Android runtime dependencies.
- [ ] Decode binary Android manifest and inspect DEX loading paths.
- [x] Map observed Android native dependencies to Xbox-side replacement work (see `analysis/PORTING_BOUNDARIES.md`).
- [ ] Inventory shaders, material binaries, audio banks, and world data formats.

Exit criterion: a reproducible dependency and asset-format report.

## Stage 1 — native Xbox 360 bring-up

- [x] Add a native Xenos GPU triangle probe and GLSL shader sources using the upstream xsdk sample API (superseded by the cube test below; build not yet verified).
- [x] Add an indexed, depth-tested, textured 3D cube with a perspective matrix and controller rotation, based on the upstream xsdk cube sample (source added; build not yet verified).
- [x] Replace the single cube with a 5×5 block-grid terrain, raised centre and per-block face geometry (source added; build not yet verified).
- [ ] Build upstream xsdk toolchain on a supported Linux/WSL host.
- [ ] Build the xsdk sample suite.
- [ ] Run the display/input/audio samples on RGH/JTAG hardware.
- [ ] Confirm logs and stable exit behavior.

Exit criterion: diagnostic title launches on real hardware and records passing checks. Xenia alone is not sufficient.

## Stage 2 — engine feasibility prototype

- [ ] Create a minimal native title with controller navigation.
- [x] Omit hidden internal faces in the initial 5×5 terrain mesh (full chunk streaming and meshing remain future work).
- [x] Generate a small, independently created test landscape procedurally.
- [ ] Load a saved test world and a dedicated block texture atlas.
- [ ] Measure memory, GPU time, CPU time, and frame pacing.
- [ ] Add storage and save/load tests.

Exit criterion: a small original voxel sandbox prototype runs reliably on hardware.

## Stage 3 — compatibility implementation

- [ ] Select a lawful source-code path: licensed engine source, or clean-room implementation.
- [ ] Replace Android lifecycle and JNI/platform services.
- [ ] Replace EGL/OpenGL ES rendering integration with an Xbox 360 graphics backend.
- [ ] Replace Android input, audio, threading, filesystem, networking, and telemetry integrations.
- [ ] Reimplement or replace unavailable online services.
- [ ] Convert or re-author assets only where format and licence permit.

Exit criterion: core engine systems run without Android runtime dependencies.

## Stage 4 — game feature port

- [ ] World generation and chunk streaming.
- [ ] Block interactions, inventory, crafting, entities, and UI.
- [ ] Audio and music.
- [ ] Save/load and world migration tests.
- [ ] Performance and memory optimization.

Exit criterion: feature checklist passes on console hardware.

## Stage 5 — release candidate

- [ ] Reproducible release build.
- [ ] Verify package integrity and executable metadata.
- [ ] Test cold boot, restart, save/load, controller disconnect/reconnect, and long sessions.
- [ ] Publish only a build that was actually compiled and tested.

## Non-goals

- Renaming an Android APK or ELF library to `.xex`.
- Claiming a successful port based only on static analysis.
- Shipping proprietary game code or assets without appropriate rights.
