# Roadmap and feasibility checklist

## Phase 0 — Feasibility

- [ ] Confirm lawful access to the game and the permissions available for modifying/reusing its assets or code.
- [ ] Identify the Xbox 360 model and RGH/JTAG setup.
- [ ] Record dashboard/kernel version and launch method (for example, Aurora or Freestyle Dash).
- [ ] Identify a supported, legally usable Xbox 360 homebrew toolchain.
- [ ] Determine whether a cloud Linux/Windows development environment can host the toolchain.
- [ ] Establish a reproducible build and deployment process.

## Phase 1 — Minimal console proof

- [ ] Build a minimal homebrew test application using the selected toolchain.
- [ ] Display a simple scene and verify controller input.
- [ ] Measure memory use and frame pacing.
- [ ] Document deployment and recovery steps.

## Phase 2 — Engine foundation

- [ ] Renderer and asset pipeline
- [ ] Input abstraction for Xbox 360 controller
- [ ] Scene and resource management
- [ ] Audio playback and mixing
- [ ] Save/configuration system
- [ ] Diagnostics and performance counters

## Phase 3 — Game implementation

A complete MiSide port cannot be promised until source-code access, asset rights, engine feasibility, and the console toolchain are verified. If those are unavailable, the viable route is an original game inspired by high-level mechanics, without copying protected assets, dialogue, or code.

## Safety and provenance

Only use files from sources you are authorized to access. Do not run unknown executables, cracks, or archives. Keep third-party assets and licenses documented.
