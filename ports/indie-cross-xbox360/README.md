# Indie Cross — Xbox 360 native port scaffold

This directory is an experimental native platform layer for an eventual Xbox 360 homebrew port. It is **not yet a playable port** and does not contain a generated XEX.

## Image asset pipeline

The upstream game stores artwork as PNG. On a computer with Python 3, convert an original image:
`python3 tools/png_to_icxr.py path/to/image.png path/to/image.icxrgba`

Place the converted file in the matching logical library path. The runtime loader validates the ICXR header and creates an Xenos RGBA texture.

## Sprite renderer

The XSDK shader toolchain compiles the GLSL vertex and pixel shaders during CMake configuration. The C renderer draws a textured quad at pixel coordinates, samples the texture with linear filtering and clamps UV coordinates. The first pass uses binary alpha cutout (pixels below 50% alpha are discarded); full alpha blending and batching are not implemented yet.

Example integration after opening the GPU and presentation:
`ICX360_SpriteRenderer renderer;`
`icx360_sprite_renderer_init(&renderer, width, height);`
`icx360_sprite_renderer_draw(&renderer, &texture, 100, 100, 256, 256, 1, 1, 1, 1);`

The current title loop remains a platform smoke test until the original game's asset paths, atlases, state logic and audio are wired into it. This directory does not claim a playable port or a generated XEX.
