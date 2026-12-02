# Adapted-base strategy — Indie Cross Xbox 360

## Selected adaptation reference

Repository inspected: https://github.com/MorenoTheCappuccinoChugger/Indie-Cross-Psych-Port

It contains separate Psych Engine mod data for characters, stages, songs, custom events, custom note types, scripts, achievements, and videos. The tree includes examples such as Bendy/Cuphead character definitions, DodgeEvent, Ink Note, Parry Note, and song-specific scripts.

## Important compatibility and licensing decision

This repository is a Psych Engine mod pack, not a standalone Xbox 360 game or an Xbox 360 executable. Its GitHub metadata does not declare a license. Therefore its code and assets must not be copied into this project or redistributed unless the rights holder grants permission.

Use it as a feature/reference checklist only. The user's supplied original Indie Cross archive remains the authoritative source for game content. This avoids silently replacing the requested edition with an incompatible or unauthorized build.

## Xbox 360 implementation route

The existing native C/XSDK runtime remains the target. Psych Engine/Haxe/Lua features must be reimplemented as native modules; the Psych Engine runtime itself cannot simply be compiled into an XEX.

Required integration order:
1. Finish source archive conversion and inspect the resulting artifact/report.
2. Compare all original charts, note types, events, song scripts, character definitions, stages, menus, and videos against the native runtime.
3. Implement missing note/event handlers and per-song state machines.
4. Implement complete character/stage animation and camera systems.
5. Implement story/freeplay menus, progression, dialogue/cutscenes, results, save data, and settings.
6. Package the XEX together with its required converted data tree.
7. Run regression tests, build the release candidate, and validate on real Xbox 360 hardware.

## Isolation and release rules

- Work only on `indie-cross-prep` and under `ports/indie-cross-xbox360/`.
- Do not modify the user's separate XEX project or unrelated branches.
- Do not publish the original archive or third-party assets as a redistributable bundle.
- Do not call the project complete until all original content and mechanics are implemented and tested on hardware.

## Current status

The current native runtime is still incomplete. The source-intake workflow has reconstructed and validated the user's archive and the 19 expected Hard charts; the latest run was still converting/staging assets at last check. No final XEX or hardware-validated complete game exists yet.
