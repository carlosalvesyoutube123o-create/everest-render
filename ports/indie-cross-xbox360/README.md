# Indie Cross — Xbox 360 port workbench

This directory is a **native platform bring-up layer**, not yet the complete Indie Cross game.

The source game is HaxeFlixel/OpenFL. Its current project uses a 1280x720 FlxGame, OpenFL audio, Context3D textures, VLC-backed MP4 playback, and several native desktop libraries. Xbox 360 is not an official OpenFL target, so the Windows executable cannot be converted into an XEX by renaming or repacking it.

## Current implementation

- XSDK native title entry point and 720p frame presentation.
- Xbox controller polling and normalized four-lane rhythm-game input.
- Safe path translation for the logical OpenFL libraries used by Indie Cross.
- A documented target asset layout that preserves original asset names and directory structure.

## Not implemented yet

- Haxe/HaxeFlixel runtime or gameplay-state bridge.
- PNG decoding and Xenos texture upload.
- OGG decoding, music/voice mixing and beat clock.
- XML atlas parsing and Flixel animation/tween/camera behavior.
- MP4 cutscene playback.
- Full menus, songs, scoring and character logic.

The current native title is a platform smoke-test scaffold. It is not advertised as a playable port.

## Build integration

This is an XSDK CMake title. Configure it with the XSDK toolchain file and build it with the XSDK toolchain installed. The resulting XEX is only the native bring-up scaffold until the missing game systems are ported.

## Asset layout

Copy the original, legally usable game assets into the following layout without renaming their files:

```
game:\assets\...                                  # preload/default
game:\libraries\songs\assets\songs\...
game:\libraries\shared\assets\shared\...
game:\libraries\bendy\assets\bendy\...
game:\libraries\sans\assets\sans\...
game:\libraries\cup\assets\cup\...
game:\libraries\customSkins\assets\customSkins\...
game:\libraries\achievements\assets\achievements\...
game:\libraries\hiddenContent\assets\hiddenContent\...
```

The path resolver in `src/icx360_assets.c` maps the original Haxe logical library names to this layout. Asset conversion is deliberately not automated yet: PNG, OGG, MP4 and XML need format-specific runtime support, not just file copying.

## Original project

- Source: https://github.com/brightfyregit/Indie-Cross-Public
- Platform SDK: https://github.com/xenosworks/xsdk

Keep the upstream source and its licence notices intact. This workbench is a separate port layer.
