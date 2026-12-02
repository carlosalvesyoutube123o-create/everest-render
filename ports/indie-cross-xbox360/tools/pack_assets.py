#!/usr/bin/env python3
"""Stage Indie Cross assets in the Xbox 360 runtime's game:\\ layout.

The source HaxeFlixel project has a preload root plus separate OpenFL libraries.
This packer maps preload to game:\\assets and each named library to
game:\\libraries\\<name>\\assets\\<name>. PNG textures are converted to ICXR
RGBA files. Oversized atlases are downscaled to the Xenos texture limit and
their Sparrow frame rectangles are scaled by the same per-axis ratio.
"""
from __future__ import annotations

import argparse
import json
import posixpath
import re
import shutil
import struct
from pathlib import Path

IMAGE_PATH = re.compile(r"(\bimagePath\s*=\s*)(['\"])(.*?)(\2)", re.IGNORECASE)
SUBTEXTURE_TAG = re.compile(r'<SubTexture\b[^>]*>', re.IGNORECASE)
GEOMETRY_ATTRIBUTE = re.compile(
    r"(\b(x|y|width|height|frameX|frameY|frameWidth|frameHeight)\s*=\s*)(['\"])(-?\d+)(\3)"
)
LIBRARIES = {
    "songs", "shared", "bendy", "sans", "cup",
    "achievements", "notes", "hiddenContent",
}
SKIP_TOP_LEVEL = {"compileData", "old"}
ICXR_HEADER_BYTES = 12
MAX_TEXTURE_DIMENSION = 4096


def _resize_rgba(width: int, height: int, rgba: bytes) -> tuple[int, int, bytes, float, float]:
    if width < 1 or height < 1 or len(rgba) != width * height * 4:
        raise ValueError("invalid RGBA image dimensions or payload")
    scale = min(1.0, MAX_TEXTURE_DIMENSION / width, MAX_TEXTURE_DIMENSION / height)
    if scale >= 1.0:
        return width, height, rgba, 1.0, 1.0

    new_width = max(1, min(MAX_TEXTURE_DIMENSION, round(width * scale)))
    new_height = max(1, min(MAX_TEXTURE_DIMENSION, round(height * scale)))
    try:
        from PIL import Image
        image = Image.frombytes("RGBA", (width, height), rgba)
        resampling = getattr(Image, "Resampling", Image).LANCZOS
        resized = image.resize((new_width, new_height), resampling)
        output = resized.tobytes()
    except ImportError:
        # Small deterministic fallback for host tests. Production intake installs
        # Pillow so multi-megapixel atlases use its optimized resampler.
        if width * height > 1_000_000:
            raise RuntimeError("Pillow is required to downscale large ICXR textures")
        output = bytearray(new_width * new_height * 4)
        for y in range(new_height):
            source_y = min(height - 1, int(y * height / new_height))
            for x in range(new_width):
                source_x = min(width - 1, int(x * width / new_width))
                source_offset = (source_y * width + source_x) * 4
                target_offset = (y * new_width + x) * 4
                output[target_offset:target_offset + 4] = rgba[source_offset:source_offset + 4]
        output = bytes(output)

    return (
        new_width, new_height, output,
        new_width / width, new_height / height,
    )


def _read_icxr(path: Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    if len(data) < ICXR_HEADER_BYTES or data[:4] != b"ICXR":
        raise ValueError(f"invalid ICXR texture header: {path}")
    width, height = struct.unpack_from("<II", data, 4)
    pixels = data[ICXR_HEADER_BYTES:]
    if width < 1 or height < 1 or len(pixels) != width * height * 4:
        raise ValueError(f"invalid ICXR texture payload: {path}")
    return width, height, pixels


def _write_icxr(path: Path, width: int, height: int, rgba: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"ICXR" + struct.pack("<II", width, height) + rgba)


def _scaled_icxr(path: Path) -> tuple[float, float, bool]:
    width, height, rgba = _read_icxr(path)
    new_width, new_height, output, scale_x, scale_y = _resize_rgba(width, height, rgba)
    if scale_x != 1.0 or scale_y != 1.0:
        _write_icxr(path, new_width, new_height, output)
        return scale_x, scale_y, True
    return 1.0, 1.0, False


def converted_atlas_xml(data: bytes, scale_x: float = 1.0, scale_y: float = 1.0,
                        image_path_override: str | None = None) -> bytes:
    text = data.decode("utf-8")

    def scale_tag(match: re.Match[str]) -> str:
        tag = match.group(0)

        def scale_attribute(attribute: re.Match[str]) -> str:
            prefix, name, quote, value, suffix = attribute.groups()
            factor = scale_y if name in {"y", "height", "frameY", "frameHeight"} else scale_x
            scaled = round(int(value) * factor)
            if name in {"width", "height", "frameWidth", "frameHeight"}:
                scaled = max(1, scaled)
            return prefix + quote + str(scaled) + suffix

        return GEOMETRY_ATTRIBUTE.sub(scale_attribute, tag)

    if scale_x != 1.0 or scale_y != 1.0:
        text = SUBTEXTURE_TAG.sub(scale_tag, text)

    def replace_image_path(match: re.Match[str]) -> str:
        prefix, quote, value, _ = match.groups()
        image_path = Path(image_path_override) if image_path_override is not None else Path(value)
        if image_path.suffix.lower() == ".png":
            image_path = image_path.with_suffix(".icxrgba")
        value = image_path.as_posix()
        return prefix + quote + value + quote

    return IMAGE_PATH.sub(replace_image_path, text).encode("utf-8")


def mapped_destination(relative: Path) -> Path | None:
    if not relative.parts:
        return None
    top = relative.parts[0]
    tail = Path(*relative.parts[1:])
    if top in SKIP_TOP_LEVEL:
        return None
    if top == "preload":
        return Path("assets") / tail
    if top in LIBRARIES:
        return Path("libraries") / top / "assets" / top / tail
    # Project.xml places videos and fonts in the default assets root.
    return Path("assets") / relative


def _normalize_image_name(value: str) -> str:
    return re.sub(r"[^a-z0-9]", "", value.lower())


def _atlas_image_details(
    xml_path: Path,
    data: bytes,
    source: Path,
    scales: dict[str, tuple[float, float]],
) -> tuple[float, float, str | None]:
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        return 1.0, 1.0, None
    match = IMAGE_PATH.search(text)
    if match is None:
        return 1.0, 1.0, None

    image_path = Path(match.group(3).replace("\\", "/"))
    candidate = (xml_path.parent / image_path).resolve()
    override = None
    if not candidate.is_file():
        search_dir = (xml_path.parent / image_path.parent).resolve()
        if not search_dir.is_dir():
            return 1.0, 1.0, None
        wanted = _normalize_image_name(image_path.stem)
        matches = [
            item for item in search_dir.iterdir()
            if item.is_file()
            and item.suffix.lower() in {".png", ".icxrgba"}
            and _normalize_image_name(item.stem) == wanted
        ]
        if not matches:
            # Some upstream atlases keep an obsolete imagePath even though the
            # correctly named sibling texture is present beside the XML.
            same_stem = [
                xml_path.with_suffix(".png"),
                xml_path.with_suffix(".icxrgba"),
            ]
            matches = [item.resolve() for item in same_stem if item.is_file()]
        if not matches:
            return 1.0, 1.0, None
        preferred = ".png" if image_path.suffix.lower() == ".png" else ".icxrgba"
        matches.sort(key=lambda item: (item.suffix.lower() != preferred, item.name.lower()))
        candidate = matches[0]
        override = posixpath.relpath(candidate.as_posix(), xml_path.parent.as_posix())

    try:
        relative = candidate.relative_to(source).as_posix()
    except ValueError:
        return 1.0, 1.0, None
    scale_x, scale_y = scales.get(relative, (1.0, 1.0))
    return scale_x, scale_y, override


def pack_assets(source: Path, destination: Path) -> dict[str, int]:
    source = source.resolve()
    destination = destination.resolve()
    if not source.is_dir():
        raise FileNotFoundError(f"assets source directory not found: {source}")
    if destination == source or source in destination.parents:
        raise ValueError("output directory must be outside the source assets directory")

    destination.mkdir(parents=True, exist_ok=True)
    files = [path for path in sorted(source.rglob("*"))
             if path.is_file() and not path.is_symlink()]
    copied = converted = resized = xml_rewritten = image_references_repaired = skipped = total_bytes = 0
    manifest: list[dict[str, object]] = []
    scales: dict[str, tuple[float, float]] = {}
    image_paths = [p for p in files if p.suffix.lower() in {".png", ".icxrgba"}]

    # Convert and size-limit every texture before touching its atlas XML.
    for path in image_paths:
        relative = path.relative_to(source)
        target_relative = mapped_destination(relative)
        if target_relative is None:
            skipped += 1
            continue
        target_relative = target_relative.with_suffix(".icxrgba")
        target = destination / target_relative
        target.parent.mkdir(parents=True, exist_ok=True)

        if path.suffix.lower() == ".png":
            from png_to_icxr import decode_png
            width, height, rgba = decode_png(path.read_bytes())
            new_width, new_height, output, scale_x, scale_y = _resize_rgba(width, height, rgba)
            _write_icxr(target, new_width, new_height, output)
            converted += 1
            was_resized = scale_x != 1.0 or scale_y != 1.0
        else:
            width, height, rgba = _read_icxr(path)
            new_width, new_height, output, scale_x, scale_y = _resize_rgba(width, height, rgba)
            if scale_x != 1.0 or scale_y != 1.0:
                _write_icxr(target, new_width, new_height, output)
                was_resized = True
            else:
                shutil.copy2(path, target)
                was_resized = False

        if was_resized:
            resized += 1
        scales[relative.as_posix()] = (scale_x, scale_y)
        size = target.stat().st_size
        total_bytes += size
        manifest.append({
            "source_path": relative.as_posix(),
            "path": target_relative.as_posix(),
            "bytes": size,
            "converted_from_png": path.suffix.lower() == ".png",
            "resized": was_resized,
            "source_dimensions": [width, height],
            "staged_dimensions": [new_width, new_height],
        })

    for path in files:
        if path.suffix.lower() in {".png", ".icxrgba"}:
            continue
        relative = path.relative_to(source)
        target_relative = mapped_destination(relative)
        if target_relative is None:
            skipped += 1
            continue
        target = destination / target_relative
        target.parent.mkdir(parents=True, exist_ok=True)

        if path.suffix.lower() == ".xml":
            original = path.read_bytes()
            scale_x, scale_y, image_path_override = _atlas_image_details(
                path, original, source, scales
            )
            payload = converted_atlas_xml(
                original, scale_x, scale_y, image_path_override
            )
            target.write_bytes(payload)
            if image_path_override is not None:
                image_references_repaired += 1
            if payload != original:
                xml_rewritten += 1
        else:
            shutil.copy2(path, target)
        size = target.stat().st_size
        total_bytes += size
        copied += 1
        manifest.append({
            "source_path": relative.as_posix(),
            "path": target_relative.as_posix(),
            "bytes": size,
            "converted_from_png": False,
            "resized": False,
            "image_reference_repaired": image_path_override is not None if path.suffix.lower() == ".xml" else False,
        })

    summary = {
        "files_copied": copied,
        "png_converted": converted,
        "textures_resized": resized,
        "image_references_repaired": image_references_repaired,
        "xml_references_rewritten": xml_rewritten,
        "files_skipped": skipped,
        "total_bytes": total_bytes,
    }
    (destination / "icx360-assets-manifest.json").write_text(
        json.dumps({"summary": summary, "files": manifest}, indent=2),
        encoding="utf-8",
    )
    return summary


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets", type=Path, help="upstream assets/ directory")
    parser.add_argument("output", type=Path, help="staging directory for the game root")
    args = parser.parse_args()
    summary = pack_assets(args.assets, args.output)
    print(json.dumps(summary, indent=2))
    print(f"Copy the contents of {args.output} to the root of the game's storage directory.")


if __name__ == "__main__":
    main()
