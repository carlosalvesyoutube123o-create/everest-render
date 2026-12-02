# Friday Night Funkin': Indie Cross — Xbox 360 port

**Status: experimental native port scaffold; not a complete game.**

The goal is a faithful Xbox 360 adaptation of the original Indie Cross release, including its complete song list, charts, characters, stages, cutscenes, boss mechanics, menus, progression, presentation and audio. The current C/XSDK project is a replacement runtime being built subsystem by subsystem; it does not execute the original Haxe/OpenFL game bytecode.

## Current implementation

- Native XSDK application loop and 720p presentation.
- Four-lane controller input and song catalog manifest.
- FNF/Psych-style chart JSON parsing, note timing, score, combo, misses, sustain handling and selected note metadata.
- Health meter, provisional health changes, Hurt Note penalty and game-over/retry state.
- OGG/Vorbis decoding and audio mixing/output adapter.
- PNG-to-ICXR conversion, texture upload, atlas parsing and basic sprite animation.
- Basic falling-note renderer and bitmap HUD.
- Host-side automated tests for core subsystems.

These are building blocks, not proof that the original game's complete content or mechanics are implemented. In particular, the current health tuning is provisional and has not been compared against every original chart.

## Required source material

A complete faithful port needs a version-specific audit of the original game data: song/chart files, event data, character definitions, animation atlases, stages, dialogue/cutscene data, sound and music references, menu assets, and the exact version's scripts. This repository currently does not contain the complete original Indie Cross asset set. Do not replace missing source material with invented charts or placeholder claims.

Use only source code and content that the project owner is authorized to adapt. The public source repository's code license does not automatically grant redistribution rights for every included character, music, image, video, font, or third-party franchise asset. Keep supplied game content separate from this port's original code and do not publish copyrighted asset bundles.

## Build and asset staging

See [PORTING_STATUS.md](PORTING_STATUS.md) for verified and missing features, and [FULL_PORT_ROADMAP.md](FULL_PORT_ROADMAP.md) for the acceptance checklist.

The current asset packer stages a supplied asset directory while preserving relative paths and converting PNG textures to ICXR. Staging assets does not imply that every game state or mechanic can use them yet.

## Validation standard

A successful XEX compilation only proves that the native executable was built. A feature is complete only after:
1. its source data is identified for the target Indie Cross version;
2. the feature is implemented and covered by host tests where possible;
3. the Xbox 360 target build succeeds;
4. the feature is exercised on actual Xbox 360 hardware and checked against the source game.

No complete-game or hardware-validation claim should be made until those conditions are met.
