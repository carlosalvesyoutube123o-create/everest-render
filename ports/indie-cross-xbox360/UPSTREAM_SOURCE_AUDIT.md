# Upstream Indie Cross source audit

## Source selected for technical reference

- Repository: https://github.com/brightfyregit/Indie-Cross-Public
- Branch inspected: `master`
- Project metadata in `Project.xml`: Indie Cross **1.5.0**
- Source commit observed in the GitHub source links: `5d1588be2d2c7f65eeabc0af3d644b69a3733a15`
- This is a technical reference. The user's 36-part archive remains the target content and must be compared before treating the versions as identical.

## Verified source inventory

The upstream tree contains 19 song folders: `bad-time`, `bad-to-the-bone`, `bonedoggle`, `burning-in-hell`, `despair`, `devils-gambit`, `final-stretch`, `freaky-machine`, `imminent-demise`, `knockout`, `last-reel`, `nightmare-run`, `ritual`, `sansational`, `satanic-funkin`, `snake-eyes`, `technicolor-tussle`, `terrible-sin`, and `whoopee`.

The source separates assets into libraries including `preload`, `songs`, `cup`, `sans`, `bendy`, and `shared`. The tree also contains 24 video files.

Relevant gameplay modules include `PlayState.hx`, `Note.hx`, `Character.hx`, `Controls.hx`, `StoryMenuState.hx`, `FreeplayState.hx`, `OptionsMenu.hx`, `CupBullet.hx`, `HudIcon.hx`, `background/BendyBoy.hx`, `background/DevilBitches.hx`, `VideoHandler.hx`, `GameOverCuphead.hx`, `SansDialogueBox.hx`, and `SansGameover.hx`.

## Source behavior discovered

### Encoded note data

The original `Main.hx` sets `dataJump = 8` for ordinary songs and `dataJump = 12` for `Bonedoggle`. `Note.hx` derives the custom note type from integer division by dataJump and the four-lane direction from modulo 4. `PlayState.hx` separately decodes ownership from the remainder within dataJump, including opponent and third-character notes.

The Xbox 360 chart importer previously treated the raw note-data value as a simple lane number and discarded values above lane 7. This lost Indie Cross custom note types and some valid player notes.

**Change now made on `indie-cross-prep`:**
- Chart parsing accepts dataJump 8 or 12.
- It decodes four-lane direction, custom note type, player/opponent ownership, and third-character exclusion using the upstream encoding.
- The decoded custom note type is preserved in `ICX360_Note.source_note_type`.
- A Bonedoggle regression test was added.

This is a parser foundation only. The actual effects for every custom note type, opponent choreography, player-three choreography, boss encounters and song-specific scripts still need their own implementations and tests.

### Character and boss systems

The upstream code has dedicated character animation definitions and per-song logic for Cuphead, Sans and Bendy. It also contains separate classes for bullets/projectiles, attack/dodge HUDs, Bendy encounter actors, Devil encounter actors, dialogue and game-over sequences. A generic four-lane renderer cannot substitute for these systems.

## Xbox 360 adaptation work still required

- Translate original song-specific logic and event timing into deterministic C state machines.
- Implement custom note types and their exact gameplay behavior.
- Implement character state machines, offsets, stage layers, camera events and opponent/player-three choreography.
- Replace unsupported HaxeFlixel/OpenFL APIs, shader behavior, video playback, input and audio paths with XSDK-compatible implementations.
- Implement title/story/freeplay/options/credits/achievements/save-data flow.
- Stage the matching source assets, convert textures, preserve atlas frame names and validate every reference.
- Run regression tests for every song and special mechanic, then test the final package on actual Xbox 360 hardware.

## Asset and licensing boundary

The upstream repository's Apache 2.0 license covers the licensed source code as stated in that repository. It does not automatically grant rights to every third-party character, soundtrack, image, video, font or trademark asset credited by the project. The port should use the user's supplied source archive for their intended local build and must not claim that all upstream assets are freely redistributable.

## Intake automation

`.github/workflows/icx360-source-intake.yml` downloads the user's 36 numbered archive parts from their existing public `Download` repository, checks each expected size, concatenates them, validates the ZIP, locates the original assets tree, checks all 19 hard charts plus instrumentals/vocals, and runs the existing PNG-to-ICXR asset packer. This is an asset-intake workflow, not an XEX build and not proof that the gameplay port is complete.
