# Friday Night Funkin': Indie Cross — Xbox 360 port

**Status: experimental native port scaffold; not a complete game.**

The goal is a faithful Xbox 360 adaptation of the original Indie Cross release, including its complete song list, charts, characters, stages, cutscenes, boss mechanics, menus, progression, presentation and audio. The current C/XSDK project is a replacement runtime being built subsystem by subsystem; it does not execute the original Haxe/OpenFL game bytecode.

## Current implementation

- Native XSDK application loop and 720p presentation.
- Four-lane controller input and song catalog manifest.
- FNF/Psych-style chart JSON parsing, note timing, score, combo, misses and sustain handling.
- Player/opponent/player-three ownership is preserved; non-player notes advance on the song clock and do not count as local-player misses.
- Indie Cross encoded note-data decoding for data_jump 8 and Bonedoggle's data_jump 12; all 14 source note IDs (standard, bones, ink, parry, tricky, flash, nightmare-run, bounce and devil-fire types) are named, preserved and regression-tested.
- Health meter, provisional health changes, Hurt Note penalty and game-over/retry state.
- OGG/Vorbis decoding and audio mixing/output adapter.
- PNG-to-ICXR conversion, texture upload, atlas parsing and basic sprite animation.
- Basic falling-note renderer and bitmap HUD.
- Source-driven catalog with all 47 discovered chart variants across 19 songs, using difficulty-specific audio where supplied.
- Host-side automated tests for core subsystems.

These are building blocks, not proof that the original game's complete content or mechanics are implemented. In particular, the current health tuning is provisional and has not been compared against every original chart.

## Required source material

A complete faithful port needs a version-specific audit of the original game data: song/chart files, event data, character definitions, animation atlases, stages, dialogue/cutscene data, sound and music references, menu assets, and the exact version's scripts. This repository currently does not contain the complete original Indie Cross asset set. Do not replace missing source material with invented charts or placeholder claims.

Use only source code and content that the project owner is authorized to adapt. The public source repository's code license does not automatically grant redistribution rights for every included character, music, image, video, font, or third-party franchise asset. Keep supplied game content separate from this port's original code and do not publish copyrighted asset bundles.

## Build and asset staging

See [PORTING_STATUS.md](PORTING_STATUS.md), [UPSTREAM_SOURCE_AUDIT.md](UPSTREAM_SOURCE_AUDIT.md), and [FULL_PORT_ROADMAP.md](FULL_PORT_ROADMAP.md) for verified source findings, missing features, and the acceptance checklist.

The asset packer converts PNG textures to ICXR, rewrites Sparrow atlas image references, and maps the original OpenFL libraries to the Xbox 360 storage layout: the preload content goes under `game:\\assets`, while named libraries go under `game:\\libraries\\<name>\\assets\\<name>`. Copy the packer's output contents to the title's storage root, preserving both `assets` and `libraries` folders. The checked-in catalog lists all 47 discovered chart variants; the asset-intake workflow regenerates it from the original assets. Chart parsing does not yet mean all song-specific mechanics are implemented.

The original asset-intake workflow reconstructs the supplied archive, validates the source charts, converts and size-limits textures, repairs atlas image references, and publishes the staged game root as three temporary artifacts. The current successful intake is [run #25](https://github.com/carlosalvesyoutube123o-create/everest-render/actions/runs/46987607916); its artifacts expire after 14 days.

To produce a **candidate** package, open GitHub Actions and run **Indie Cross Xbox 360 XEX build and package** with `build_candidate=true` and `confirm_final_release=false`. The workflow downloads the latest successful asset-intake artifacts, builds the XEX, validates the catalog, asset manifest, atlas image references and texture dimensions, then packages the XEX with the full asset tree. A candidate package is for testing only and is not a claim of a finished or hardware-verified port.

## Validation standard

A successful XEX compilation only proves that the native executable was built. A feature is complete only after:
1. its source data is identified for the target Indie Cross version;
2. the feature is implemented and covered by host tests where possible;
3. the Xbox 360 target build succeeds;
4. the feature is exercised on actual Xbox 360 hardware and checked against the source game.

No complete-game or hardware-validation claim should be made until those conditions are met.
