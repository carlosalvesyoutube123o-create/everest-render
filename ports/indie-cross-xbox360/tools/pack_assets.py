#!/usr/bin/env python3
"""Stage an original Indie Cross assets tree for the native Xbox 360 port.

Copy the contents of the upstream assets/ directory to a staging directory.
PNG files become ICXR RGBA files; Sparrow XML imagePath references are updated
to the converted extension. Other assets (JSON, OGG, MP4, XML, etc.) are copied
without changing their relative paths. Copy the staging directory contents to
the console's game:\assets directory.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
from pathlib import Path

from png_to_icxr import decode_png, write_icxr

IMAGE_PATH = re.compile(r'(\bimagePath\s*=\s*)(["\'])(.*?)(\2)', re.IGNORECASE)


def converted_atlas_xml(data: bytes) -> bytes:
    text = data.decode("utf-8")

    def replace(match: re.Match[str]) -> str:
        prefix, quote, value, _ = match.groups()
        path = Path(value)
        if path.suffix.lower() == ".png":
            value = str(path.with_suffix(".icxrgba")).replace("\\", "/")
        return prefix + quote + value + quote

    return IMAGE_PATH.sub(replace, text).encode("utf-8")


def pack_assets(source: Path, destination: Path) -> dict[str, int]:
    source = source.resolve()
    destination = destination.resolve()
    if not source.is_dir():
        raise FileNotFoundError(f"assets source directory not found: {source}")
    if destination == source or source in destination.parents:
        raise ValueError("output directory must be outside the source assets directory")

    destination.mkdir(parents=True, exist_ok=True)
    copied = converted = xml_rewritten = total_bytes = 0
    manifest: list[dict[str, object]] = []

    for path in sorted(source.rglob("*")):
        if not path.is_file() or path.is_symlink():
            continue
        relative = path.relative_to(source)
        if any(part in ("", ".", "..") for part in relative.parts):
            raise ValueError(f"unsafe asset path: {relative}")

        if path.suffix.lower() == ".png":
            width, height, rgba = decode_png(path.read_bytes())
            target_relative = relative.with_suffix(".icxrgba")
            target = destination / target_relative
            target.parent.mkdir(parents=True, exist_ok=True)
            write_icxr(target, width, height, rgba)
            converted += 1
            size = target.stat().st_size
        else:
            target_relative = relative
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
            "path": target_relative.as_posix(),
            "bytes": size,
            "converted_from_png": path.suffix.lower() == ".png",
        })

    summary = {
        "files_copied": copied,
        "png_converted": converted,
        "xml_references_rewritten": xml_rewritten,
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
    parser.add_argument("output", type=Path, help="staging directory for game:\\assets")
    args = parser.parse_args()
    summary = pack_assets(args.assets, args.output)
    print(json.dumps(summary, indent=2))
    print(f"Copy the contents of {args.output} to game:\\assets on the console.")


if __name__ == "__main__":
    main()
