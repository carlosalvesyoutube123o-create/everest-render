# Indie Cross — Xbox 360 native port scaffold

This directory is an experimental native platform layer for an eventual Xbox 360 homebrew port. It is **not yet a playable port** and does not contain a generated XEX.

## Image asset pipeline

Convert original PNG artwork on a computer with Python 3:
`python3 tools/png_to_icxr.py path/to/image.png path/to/image.icxrgba`
The runtime loader validates the ICXR header and creates a Xenos RGBA texture.

## Atlas and animation support

`icx360_atlas_parse` reads the project's Sparrow/Adobe Animate `TextureAtlas` XML, including the `SubTexture` rectangle and optional `frameX/frameY/frameWidth/frameHeight` trim metadata. It uses caller-provided memory and has no third-party XML dependency.

`icx360_animation_from_prefix` collects matching frame names in atlas order (for example `idle`) and `icx360_animation_update` advances a looping or one-shot animation using elapsed milliseconds. The host tests cover parsing, trim metadata, prefix selection, looping and one-shot completion.

## Sprite renderer

The XSDK shader toolchain compiles the GLSL vertex and pixel shaders during CMake configuration. The C renderer draws textured quads at pixel coordinates and can draw atlas subframes using their UV rectangles and trim offsets. It samples with linear filtering. Smooth alpha blending is enabled; batching is not implemented yet.

The current title loop remains a platform smoke test: song loading and the renderer are subsystems, but no song-selection or gameplay state currently calls them. No playable port or XEX is claimed.

## Rhythm gameplay core

The platform-independent rhythm core accepts a sorted array of four-lane notes in milliseconds and evaluates lane presses with configurable Sick/Good/Bad windows. It tracks score, combo, misses, hit count, accuracy, pause and reset. It is initialized by the song loader and updated from the audio mixer's rendered-frame clock, but the title loop does not yet drive it.

## Original chart JSON importer

`icx360_chart_parse` reads the original Psych/FNF `song.notes[].sectionNotes` layout, uses `mustHitSection` to select the local player's side, maps its four lanes, preserves sustain lengths, and sorts notes by timestamp. Opponent and extra mechanic lanes are skipped rather than misrepresented as player notes. BPM metadata and section count are returned separately. This parser is tested against a compact fixture; full-song files and special Indie Cross mechanics still require validation.

## Audio output layer

The native audio layer mixes up to eight stereo floating-point PCM voices at 48 kHz into XSDK's six-channel, 256-sample audio frames. Output is channel-planar as required by XSDK: 256 samples per channel, in front-left, front-right, center, LFE, rear-left and rear-right order. It supports linear resampling, volume, looping, pause and stop, and exposes a device pump for the XSDK audio queue. The mixer and transport controls have host tests. XSDK's required planar channel layout is covered by tests.

## OGG/Vorbis decoding

The project includes the single-file stb_vorbis decoder (public domain / MIT; see `third_party/STB-LICENSE.txt`). `icx360_ogg_load` decodes an OGG file to stereo float PCM, and `icx360_ogg_play` attaches it to the mixer. This currently decodes the complete file into memory; streaming is still needed for large songs but original track paths have not yet been wired into a song-selection/gameplay state.

## Song loader and synchronization

`icx360_song_load` resolves the chart and audio paths through the logical asset-library mapper, imports the original chart, initializes the rhythm state and decodes the instrumental plus optional vocal track. `icx360_song_start`, `icx360_song_update` and `icx360_song_pause` connect score timing to the audio mixer's rendered-frame clock. Callers still need to run the XSDK audio pump continuously and supply the exact original chart/audio paths; full-song loading currently uses memory-resident decoded PCM.

## Gameplay session controller

`icx360_session` binds a loaded song to the mixer and coordinates ready, playing, paused, results and error states. It routes four-lane input to the rhythm engine, pauses/resumes both audio voices, supports restart and returns to ready when cancelled from pause/results. It is a tested state controller; a rendered menu/HUD and the title loop still need to call it.

## Original asset staging

On a computer with Python 3, run:

    python3 tools/pack_assets.py /path/to/Indie-Cross/assets ./icx360-game-assets

The packer preserves relative paths for charts, OGG, MP4, XML and other source files, converts PNG textures to ICXR, rewrites atlas `imagePath` references, and writes an asset manifest. Copy the contents of the staging directory to `game:\\assets`. This prepares files; it does not make unimplemented game states playable.
