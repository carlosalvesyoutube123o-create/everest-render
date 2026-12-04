#!/usr/bin/env python3
"""Generate a playable catalog from every recognized chart difficulty in source assets."""
from __future__ import annotations
import argparse
import json
import re
from pathlib import Path

DIFFICULTIES = {
    "easy": "EASY", "normal": "NORMAL", "hard": "HARD",
    "erect": "ERECT", "nightmare": "NIGHTMARE",
    "devilish": "DEVILISH", "genocidal": "GENOCIDAL", "demonic": "DEMONIC",
}
SUFFIX = re.compile(r"[-_.](easy|normal|hard|erect|nightmare|devilish|genocidal|demonic)$", re.I)

def generate(assets: Path, output: Path) -> list[str]:
    data, songs = assets / "data", assets / "songs"
    if not data.is_dir() or not songs.is_dir():
        raise SystemExit("expected source assets/data and assets/songs")
    rows: list[str] = []
    for folder in sorted(p for p in data.iterdir() if p.is_dir()):
        audio = songs / folder.name
        for chart in sorted(folder.glob("*.json")):
            match = SUFFIX.search(chart.stem)
            if match:
                difficulty = DIFFICULTIES[match.group(1).lower()]
            elif chart.stem.lower() == folder.name.lower():
                # Some source builds ship a base chart without a difficulty suffix.
                difficulty = "DEFAULT"
            else:
                continue
            try:
                payload = json.loads(chart.read_text(encoding="utf-8"))
            except (OSError, UnicodeDecodeError, json.JSONDecodeError):
                continue
            if not isinstance(payload, dict) or not isinstance(payload.get("song"), dict):
                continue
            suffix = match.group(1).lower() if match else ""
            difficulty_inst = audio / f"Inst-{suffix}.ogg" if suffix else None
            difficulty_vocals = audio / f"Voices-{suffix}.ogg" if suffix else None
            instrumental = difficulty_inst if difficulty_inst and difficulty_inst.is_file() else audio / "Inst.ogg"
            if not instrumental.is_file():
                continue
            vocals = difficulty_vocals if difficulty_vocals and difficulty_vocals.is_file() else audio / "Voices.ogg"
            display = f"{folder.name} [{difficulty}]"
            rows.append("|".join((
                display, f"data/{folder.name}/{chart.name}",
                f"{folder.name}/{instrumental.name}",
                f"{folder.name}/{vocals.name}" if vocals.is_file() else "",
            )))
    if not rows:
        raise SystemExit("no recognized chart difficulties with matching instrumental audio")
    if len(rows) > 256:
        raise SystemExit(f"{len(rows)} chart variants exceed runtime catalog capacity (256)")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        "# Generated from original assets; one entry per chart difficulty.\n"
        + "\n".join(rows) + "\n", encoding="utf-8"
    )
    return rows

def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("assets", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    rows = generate(args.assets, args.output)
    print(f"Generated {len(rows)} playable song/difficulty entries: {args.output}")

if __name__ == "__main__":
    main()
