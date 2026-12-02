#!/usr/bin/env python3
"""Run the native Xbox 360 chart importer against every chart-shaped source JSON."""
from __future__ import annotations
import argparse
import json
import subprocess
from pathlib import Path

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets", type=Path)
    parser.add_argument("validator", type=Path)
    args = parser.parse_args()
    data = args.assets / "data"
    if not data.is_dir() or not args.validator.is_file():
        raise SystemExit("expected assets/data and a compiled chart validator")
    charts = []
    ignored = []
    for folder in sorted(p for p in data.iterdir() if p.is_dir()):
        for path in sorted(folder.glob("*.json")):
            try:
                payload = json.loads(path.read_text(encoding="utf-8"))
            except (OSError, UnicodeDecodeError, json.JSONDecodeError):
                ignored.append(path)
                continue
            if not isinstance(payload, dict) or not isinstance(payload.get("song"), dict):
                ignored.append(path)
                continue
            charts.append((path, 12 if folder.name.lower() == "bonedoggle" else 8))
    if not charts:
        raise SystemExit("no chart-shaped JSON files found")
    failures = []
    for path, data_jump in charts:
        result = subprocess.run(
            [str(args.validator), str(path), str(data_jump)],
            text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        )
        if result.returncode:
            failures.append((path, result.stdout.strip()))
        else:
            print(f"PASS {path.relative_to(args.assets)} (data_jump={data_jump})")
    print(f"Validated {len(charts)} chart files; ignored {len(ignored)} non-chart JSON files.")
    if failures:
        for path, output in failures:
            print(f"FAIL {path.relative_to(args.assets)}\\n{output}")
        raise SystemExit(f"{len(failures)} of {len(charts)} source charts failed import")
if __name__ == "__main__":
    main()
