#!/usr/bin/env python3
"""Inspect APK ZIP contents and report native library ABI metadata.

Uses only Python's standard library plus readelf (for ELF metadata).
Does not modify the APK or extract proprietary game assets.
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import shutil
import subprocess
import zipfile


def run_readelf(path: str) -> dict:
    if not shutil.which("readelf"):
        return {"error": "readelf not installed"}
    try:
        header = subprocess.run(
            ["readelf", "-h", path], check=True, capture_output=True, text=True
        ).stdout
        dynamic = subprocess.run(
            ["readelf", "-d", path], check=True, capture_output=True, text=True
        ).stdout
    except subprocess.CalledProcessError as exc:
        return {"error": exc.stderr.strip() or str(exc)}

    fields = {}
    for line in header.splitlines():
        for label in ("Class", "Data", "Machine", "Type"):
            if label + ":" in line:
                fields[label.lower()] = line.split(":", 1)[1].strip()
    needed = []
    for line in dynamic.splitlines():
        if "(NEEDED)" in line and "Shared library:" in line:
            needed.append(line.split("Shared library:", 1)[1].strip().strip("[]"))
    fields["needed_libraries"] = needed
    return fields


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("apk", help="Path to APK file")
    parser.add_argument("--output", help="Write JSON report to this path")
    args = parser.parse_args()

    report = {"apk": os.path.abspath(args.apk), "size_bytes": os.path.getsize(args.apk)}
    with zipfile.ZipFile(args.apk) as apk:
        entries = apk.infolist()
        report["entry_count"] = len(entries)
        report["zip_integrity"] = "passed" if apk.testzip() is None else "failed"
        report["top_level_counts"] = dict(collections.Counter(
            entry.filename.split("/", 1)[0] for entry in entries
        ))
        report["extension_counts"] = dict(collections.Counter(
            os.path.splitext(entry.filename)[1].lower() or "[no extension]"
            for entry in entries
        ))
        report["native_libraries"] = []
        for entry in entries:
            if entry.filename.startswith("lib/") and entry.filename.endswith(".so"):
                item = {
                    "path": entry.filename,
                    "size_bytes": entry.file_size,
                    "compressed_bytes": entry.compress_size,
                }
                # Stream only native libraries to a temporary file when readelf is available.
                if shutil.which("readelf"):
                    import tempfile
                    with tempfile.NamedTemporaryFile() as temp:
                        with apk.open(entry) as source:
                            shutil.copyfileobj(source, temp)
                        temp.flush()
                        item["elf"] = run_readelf(temp.name)
                report["native_libraries"].append(item)

    rendered = json.dumps(report, indent=2, sort_keys=True)
    if args.output:
        with open(args.output, "w", encoding="utf-8") as output:
            output.write(rendered + "\n")
    print(rendered)
    return 0 if report["zip_integrity"] == "passed" else 2


if __name__ == "__main__":
    raise SystemExit(main())
