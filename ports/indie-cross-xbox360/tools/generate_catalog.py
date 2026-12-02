#!/usr/bin/env python3
"""Generate a playable catalog from every recognized chart difficulty in source assets."""
from __future__ import annotations
import argparse
import json
import re
from pathlib import Path

DIFFICULTIES = {
    "easy": "EASY",
    "normal": "NORMAL",
    "hard": "HARD",
    "erect": "ERECT",
    "nightmare": "NIGHTMARE",
    "devilish": "DEVILISH",
    "genocidal": "GENOCIDAL",
    "demonic": "DEMONIC",
}
SUFFIX = re.compile(r"[-_.](easy|normal|hard|erect|nightmare|devilish|genocidal|demonic)$", re.I)

def generate(assets: Path, output: Path) -> list[str]:
    data = assets / "data"
    songs = assets / "songs"
    if not data.is_dir() or not songs.is_dir():
        raise SystemExit("expected source assets/data and assets/songs")
    rows: list[str] = []
    for folder in sorted(p for p in data.iterdir() if p.is_dir()):
        audio = songs / folder.name
        inst = audio / "Inst.ogg"
        if not inst.is_file():
            continue
        for chart in sorted(folder.glob("*.json")):
            match = SUFFIX.search(chart.stem)
            if not match:
                continue
            difficulty = match.group(1).lower()
            # Reject JSON files that are not chart-shaped instead of listing arbitrary data.
            try:
                payload = json.loads(chart.read_text(encoding="utf-8"))
            except (OSError, UnicodeDecodeError, json.JSONDecodeError):
                continue
            if not isinstance(payload, dict) or not isinstance(payload.get("song"), dict):
                continue
            vocals = audio / "Voices.ogg"
            display = f"{folder.name} [{DIFFICULTIES[difficulty]}]"
            rows.append("|".join((
                display,
                f"data/{folder.name}/{chart.name}",
                f"{folder.name}/Inst.ogg",
                f"{folder.name}/Voices.ogg" if vocals.is_file() else "",
            )))
    if not rows:
        raise SystemExit("no recognized chart difficulties with matching instrumental audio")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(
        "# Generated from the supplied original assets; one entry per chart difficulty.\\n"
        + "\\n".join(rows) + "\\n",
        encoding="utf-8",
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
