#!/usr/bin/env python3
"""Convert non-interlaced 8-bit PNG images to the ICXR RGBA asset format.

ICXR layout: b"ICXR", little-endian uint32 width, uint32 height, then
width*height RGBA bytes. Uses only Python's standard library.
"""
from __future__ import annotations

import argparse
import io
import struct
import zlib
from pathlib import Path


def paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else (b if pb <= pc else c)


def decode_png(data: bytes) -> tuple[int, int, bytes]:
    # Prefer Pillow's C-backed decoder for large sprite atlases; retain the
    # standard-library decoder below as a fallback for minimal environments.
    try:
        from PIL import Image
    except ImportError:
        Image = None

    if Image is not None:
        try:
            with Image.open(io.BytesIO(data)) as image:
                image.load()
                rgba_image = image.convert("RGBA")
                return rgba_image.width, rgba_image.height, rgba_image.tobytes()
        except Exception as exc:
            # Some legacy atlases trigger Pillow-specific limits or decoder
            # edge cases. The strict stdlib decoder remains the compatibility
            # fallback, so one unusual image does not abort the entire pack.
            print(f" Pillow decoder fallback: {exc}")
    
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("not a PNG file")

    pos = 8
    width = height = color_type = bit_depth = interlace = None
    palette = b""
    transparency = b""
    compressed = bytearray()

    while pos + 12 <= len(data):
        length = struct.unpack_from(">I", data, pos)[0]
        kind = data[pos + 4:pos + 8]
        start = pos + 8
        end = start + length
        if end + 4 > len(data):
            raise ValueError("truncated PNG chunk")
        payload = data[start:end]
        if kind == b"IHDR":
            width, height, bit_depth, color_type, comp, filt, interlace = struct.unpack(">IIBBBBB", payload)
            if comp != 0 or filt != 0:
                raise ValueError("unsupported PNG compression or filter method")
        elif kind == b"PLTE":
            palette = payload
        elif kind == b"tRNS":
            transparency = payload
        elif kind == b"IDAT":
            compressed.extend(payload)
        elif kind == b"IEND":
            break
        pos = end + 4

    if width is None or height is None or width < 1 or height < 1:
        raise ValueError("missing or invalid IHDR")
    if bit_depth != 8 or interlace != 0:
        raise ValueError("only non-interlaced 8-bit PNG is supported")

    channels_by_type = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}
    if color_type not in channels_by_type:
        raise ValueError(f"unsupported PNG color type: {color_type}")
    if color_type == 3 and (not palette or len(palette) % 3):
        raise ValueError("indexed PNG has no valid palette")

    channels = channels_by_type[color_type]
    stride = width * channels
    raw = zlib.decompress(bytes(compressed))
    expected = height * (stride + 1)
    if len(raw) != expected:
        raise ValueError("unexpected decompressed PNG size")

    rows: list[bytes] = []
    offset = 0
    previous = bytearray(stride)
    for _ in range(height):
        filter_type = raw[offset]
        offset += 1
        scan = bytearray(raw[offset:offset + stride])
        offset += stride
        for i in range(stride):
            left = scan[i - channels] if i >= channels else 0
            above = previous[i]
            upper_left = previous[i - channels] if i >= channels else 0
            if filter_type == 1:
                scan[i] = (scan[i] + left) & 255
            elif filter_type == 2:
                scan[i] = (scan[i] + above) & 255
            elif filter_type == 3:
                scan[i] = (scan[i] + ((left + above) // 2)) & 255
            elif filter_type == 4:
                scan[i] = (scan[i] + paeth(left, above, upper_left)) & 255
            elif filter_type != 0:
                raise ValueError(f"unknown PNG filter: {filter_type}")
        rows.append(bytes(scan))
        previous = scan

    rgba = bytearray(width * height * 4)
    out = 0
    for row in rows:
        for x in range(width):
            p = x * channels
            if color_type == 6:
                r, g, b, a = row[p:p + 4]
            elif color_type == 2:
                r, g, b = row[p:p + 3]
                a = 255
            elif color_type == 0:
                r = g = b = row[p]
                a = 255
            elif color_type == 4:
                r = g = b = row[p]
                a = row[p + 1]
            else:
                index = row[p]
                palette_pos = index * 3
                if palette_pos + 3 > len(palette):
                    raise ValueError("palette index out of range")
                r, g, b = palette[palette_pos:palette_pos + 3]
                a = transparency[index] if index < len(transparency) else 255
            rgba[out:out + 4] = bytes((r, g, b, a))
            out += 4
    return width, height, bytes(rgba)


def write_icxr(output: Path, width: int, height: int, rgba: bytes) -> None:
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(b"ICXR" + struct.pack("<II", width, height) + rgba)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path, nargs="?")
    args = parser.parse_args()
    output = args.output or args.input.with_suffix(".icxrgba")
    width, height, rgba = decode_png(args.input.read_bytes())
    write_icxr(output, width, height, rgba)
    print(f"{args.input} -> {output} ({width}x{height}, {len(rgba)} RGBA bytes)")


if __name__ == "__main__":
    main()
