# Indie Cross — Xbox 360 native port scaffold

This directory is an experimental native platform layer for an eventual Xbox 360 homebrew port. It is **not yet a playable port** and does not contain a generated XEX.

## Image asset pipeline

The upstream game stores artwork as PNG. The target-side texture loader currently consumes a small pre-converted format so PNG decompression does not need to run on the console:

1. On a computer with Python 3, convert each original PNG:
   `python3 tools/png_to_icxr.py path/to/image.png path/to/image.icxrgba`
2. Place the converted file in the same logical library location under the game's asset layout.
3. Load it with `icx360_texture_load(&texture, "shared", "images/example.icxrgba")`.
4. Release it with `icx360_texture_unload(&texture)`.

The converter supports non-interlaced 8-bit PNG color types grayscale, grayscale+alpha, RGB, RGBA and indexed palette (including palette transparency). It uses only Python's standard library. The runtime loader validates the ICXR header, dimensions and exact payload length before creating an Xenos RGBA texture.

ICXR files contain a 12-byte header (`ICXR`, little-endian width, little-endian height), followed by tightly packed 8-bit RGBA pixels. The runtime currently caps each image at 4096x4096 and 64 MiB of pixel data.

This stage supplies texture decoding/upload only. A sprite shader, quad batch, blend modes, camera transforms, XML atlas animation and actual game states are still required.
