# MiSide 360 — Research & Porting Project

> Independent compatibility research and original implementation project for Xbox 360.
> This repository does not contain proprietary MiSide game files, extracted assets, executables, cracks, or copyrighted source code.

## Current status

**Phase 0 — Feasibility and requirements.** No game files or development PC are currently available. The target console is an Xbox 360 with RGH/JTAG.

This is not a direct conversion of the Windows executable. A complete port would require a lawful source-code/license path or a clean-room reimplementation of the required game systems, plus an Xbox 360-compatible toolchain and extensive hardware testing.

## Constraints

- The Xbox 360 is a PowerPC-based platform with a constrained shared-memory budget.
- Modern Unity PC builds are not directly executable on Xbox 360.
- GitHub can host source, documentation, and potentially CI workflows, but it does not by itself provide a licensed Xbox 360 compiler, SDK, emulator, or physical-console testing.
- Android is currently the only device available to the project owner. Initial work must therefore be browser/cloud-friendly.

## Planned phases

1. **Feasibility:** establish legal asset/source access, toolchain options, and console setup.
2. **Technical prototype:** prove a minimal homebrew application can build and run on the target console.
3. **Engine foundation:** input, rendering, scene loading, audio, save data, and resource management.
4. **Original game implementation:** recreate required mechanics and content only where legally permitted.
5. **Optimization and QA:** memory, frame time, stability, and controller testing.

## Immediate next step

Identify whether a Windows/Linux cloud development environment is available and document the exact Xbox 360 dashboard/launch environment. Do not download or run unknown game archives or executable files.
