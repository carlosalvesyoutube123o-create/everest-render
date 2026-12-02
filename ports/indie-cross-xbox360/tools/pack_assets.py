#!/usr/bin/env python3
"""Stage Indie Cross assets in the Xbox 360 runtime's game:\ layout.

The source HaxeFlixel project has a preload root plus separate OpenFL libraries.
This packer maps preload to game:\assets and each named library to
game:\libraries\<name>\assets\<name>. PNG textures are converted to ICXR RGBA
files and Sparrow XML imagePath references are updated.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
from pathlib import Path

IMAGE_PATH = re.compile(r'(\bimagePath\s*=\s*)(["\'])(.*?)(\2)', re.IGNORECASE)
LIBRARIES = {
    "songs", "shared", "bendy", "sans", "cup",
    "achievements", "notes", "hiddenContent",
}
SKIP_TOP_LEVEL = {"compileData", "old"}


def converted_atlas_xml(data: bytes) -> bytes:
    text = data.decode("utf-8")

    def replace(match: re.Match[str]) -> str:
        prefix, quote, value, _ = match.groups()
        path = Path(value)
        if path.suffix.lower() == ".png":
            value = str(path.with_suffix(".icxrgba")).replace("\\", "/")
        return prefix + quote + value + quote

    return IMAGE_PATH.sub(replace, text).encode("utf-8")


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


def pack_assets(source: Path, destination: Path) -> dict[str, int]:
    source = source.resolve()
    destination = destination.resolve()
    if not source.is_dir():
        raise FileNotFoundError(f"assets source directory not found: {source}")
    if destination == source or source in destination.parents:
        raise ValueError("output directory must be outside the source assets directory")

    destination.mkdir(parents=True, exist_ok=True)
    copied = converted = xml_rewritten = skipped = total_bytes = 0
    manifest: list[dict[str, object]] = []

    for path in sorted(source.rglob("*")):
        if not path.is_file() or path.is_symlink():
            continue
        relative = path.relative_to(source)
        if any(part in ("", ".", "..") for part in relative.parts):
            raise ValueError(f"unsafe asset path: {relative}")
        target_relative = mapped_destination(relative)
        if target_relative is None:
            skipped += 1
            continue

        if path.suffix.lower() == ".png":
            from png_to_icxr import decode_png, write_icxr
            width, height, rgba = decode_png(path.read_bytes())
            target_relative = target_relative.with_suffix(".icxrgba")
            target = destination / target_relative
            target.parent.mkdir(parents=True, exist_ok=True)
            write_icxr(target, width, height, rgba)
            converted += 1
            size = target.stat().st_size
        else:
            target = destination / target_relative
            target.parent.mkdir(parents=True, exist_ok=True)
            if path.suffix.lower() == ".xml":
                original = path.read_bytes()
                payload = converted_atlas_xml(original)
                target.write_bytes(payload)
                if payload != original:
                    xml_rewritten += 1
            else:
                shutil.copy2(path, target)
            copied += 1
            size = target.stat().st_size

        total_bytes += size
        manifest.append({
            "source_path": relative.as_posix(),
            "path": target_relative.as_posix(),
            "bytes": size,
            "converted_from_png": path.suffix.lower() == ".png",
        })

    summary = {
        "files_copied": copied,
        "png_converted": converted,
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
