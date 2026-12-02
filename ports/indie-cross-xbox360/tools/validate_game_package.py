#!/usr/bin/env python3
"""Validate the assembled Xbox 360 game root before publishing its package."""
from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path


MAX_TEXTURE_DIMENSION = 4096


def validate_package(root: Path, require_xex: bool = True) -> dict[str, int]:
    root = root.resolve()
    manifest_path = root / "icx360-assets-manifest.json"
    catalog_path = root / "assets" / "data" / "icx360_catalog.txt"
    errors: list[str] = []

    if require_xex:
        xex = root / "indie_cross_xbox360.xex"
        if not xex.is_file() or xex.stat().st_size == 0:
            errors.append("missing or empty indie_cross_xbox360.xex")

    if not manifest_path.is_file():
        errors.append("missing icx360-assets-manifest.json")
        manifest = {"files": []}
    else:
        try:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
            errors.append(f"invalid asset manifest: {exc}")
            manifest = {"files": []}

    missing_files = 0
    checked_files = 0
    for entry in manifest.get("files", []):
        relative = Path(str(entry.get("path", "")))
        if not relative.parts or relative.is_absolute() or ".." in relative.parts:
            errors.append(f"unsafe asset path in manifest: {relative}")
            continue
        target = root / relative
        checked_files += 1
        if not target.is_file():
            missing_files += 1
            errors.append(f"missing staged asset: {relative}")

    if not catalog_path.is_file():
        errors.append("missing assets/data/icx360_catalog.txt")
        catalog_text = ""
    else:
        catalog_text = catalog_path.read_text(encoding="utf-8")

    if chr(92) + "n" in catalog_text:
        errors.append("catalog contains literal backslash-n instead of line breaks")

    rows = [
        line for line in catalog_text.splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    seen_charts: set[str] = set()
    for line_number, line in enumerate(rows, 1):
        fields = line.split("|")
        if len(fields) != 4:
            errors.append(f"catalog line {line_number} must have four fields")
            continue
        _display, chart, instrumental, vocals = fields
        if chart in seen_charts:
            errors.append(f"duplicate chart entry: {chart}")
        seen_charts.add(chart)
        for label, relative, base in (
            ("chart", chart, root / "assets"),
            ("instrumental", instrumental, root / "libraries" / "songs" / "assets" / "songs"),
        ):
            path_value = Path(relative)
            if not relative or path_value.is_absolute() or ".." in path_value.parts:
                errors.append(f"unsafe {label} path in catalog: {relative}")
            elif not (base / path_value).is_file():
                errors.append(f"missing {label} referenced by catalog: {relative}")
        if vocals:
            vocals_path = Path(vocals)
            if vocals_path.is_absolute() or ".." in vocals_path.parts:
                errors.append(f"unsafe vocals path in catalog: {vocals}")
            elif not (root / "libraries" / "songs" / "assets" / "songs" / vocals_path).is_file():
                errors.append(f"missing vocals referenced by catalog: {vocals}")

    atlas_references_checked = 0
    image_path_pattern = re.compile(r"""\\bimagePath\\s*=\\s*(['"])(.*?)\\1""", re.IGNORECASE)
    for xml_path in root.rglob("*.xml"):
        try:
            xml_text = xml_path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError):
            continue
        match = image_path_pattern.search(xml_text)
        if match is None:
            continue
        atlas_references_checked += 1
        relative_image = Path(match.group(2).replace("\\\\", "/"))
        image_target = (xml_path.parent / relative_image).resolve()
        try:
            image_target.relative_to(root)
        except ValueError:
            errors.append(f"atlas image path escapes game root: {xml_path.relative_to(root)}")
            continue
        if not image_target.is_file():
            errors.append(
                f"missing atlas image referenced by {xml_path.relative_to(root)}: {relative_image}"
            )

    checked_textures = 0
    for entry in manifest.get("files", []):
        relative = Path(str(entry.get("path", "")))
        if relative.suffix.lower() != ".icxrgba":
            continue
        target = root / relative
        if not target.is_file():
            continue
        with target.open("rb") as file:
            header = file.read(12)
        if len(header) != 12 or header[:4] != b"ICXR":
            errors.append(f"invalid ICXR header: {relative}")
            continue
        width, height = struct.unpack_from("<II", header, 4)
        if width < 1 or height < 1 or width > MAX_TEXTURE_DIMENSION or height > MAX_TEXTURE_DIMENSION:
            errors.append(f"ICXR dimensions exceed Xenos limit: {relative} ({width}x{height})")
            continue
        expected_size = 12 + width * height * 4
        if target.stat().st_size != expected_size:
            errors.append(f"ICXR payload size mismatch: {relative}")
            continue
        checked_textures += 1

    if not rows:
        errors.append("catalog has no playable entries")
    if len(rows) > 256:
        errors.append(f"catalog has {len(rows)} entries; runtime capacity is 256")

    if errors:
        raise ValueError("\n".join(errors))

    return {
        "manifest_files_checked": checked_files,
        "catalog_entries": len(rows),
        "textures_checked": checked_textures,
        "atlas_references_checked": atlas_references_checked,
        "missing_files": missing_files,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game_root", type=Path)
    parser.add_argument("--allow-no-xex", action="store_true")
    args = parser.parse_args()
    summary = validate_package(args.game_root, require_xex=not args.allow_no_xex)
    print(json.dumps(summary, indent=2))
    print("Xbox 360 game package validation: PASS")


if __name__ == "__main__":
    main()
