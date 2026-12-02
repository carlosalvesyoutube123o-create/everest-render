# Adapted-base strategy — Indie Cross Xbox 360

## Decision

Use the existing Indie Cross Psych Engine adaptation as a behavioral reference for the Xbox 360 port, while retaining the user's supplied original build as the authoritative source for assets, songs, charts, and version identity.

This is an adaptation of the porting approach, not a claim that a PC/Android Psych Engine build can be compiled directly into an Xbox 360 XEX.

## Why this route

- The current Xbox 360 branch is a native C/XSDK runtime and does not execute Haxe/OpenFL/Flixel or Psych Engine code.
- A Psych Engine-based Indie Cross edition provides a useful reference for mod-specific chart conventions, scripts, custom note types, events, and mechanics.
- Replacing the Xbox 360 runtime with the Psych Engine runtime would not solve the Xbox 360 platform requirement.
- The original user-provided archive remains the source of truth; alternate-edition assets must not silently replace it.

## Integration rules

1. Keep all work on `indie-cross-prep` and inside `ports/indie-cross-xbox360/`.
2. Do not touch the separate XEX project or unrelated branches.
3. Treat third-party ports as references unless their license and redistribution permissions are verified.
4. Port behavior into native Xbox 360 C modules; do not copy an entire third-party engine or redistribute its bundled assets.
5. Preserve the original songs, charts, difficulties, characters, stages, and presentation wherever they exist in the user's archive.
6. Record any source-version mismatch instead of silently substituting content.

## Work sequence

- Finish and inspect the current original-archive asset conversion and full chart/difficulty audit.
- Compare source chart events, custom note types, scripts, and special mechanics against the adaptation reference.
- Build a per-song compatibility matrix with missing/implemented behavior.
- Implement missing behavior in isolated native runtime modules with host tests.
- Integrate menus, characters, stages, cutscenes, audio, and progression.
- Run release builds only after automated acceptance checks; then test on real Xbox 360 hardware.

## Current limitation

The current intake workflow is still converting/staging assets. No final XEX is being produced by this change, and this strategy document does not mean the game is complete or hardware-validated.
