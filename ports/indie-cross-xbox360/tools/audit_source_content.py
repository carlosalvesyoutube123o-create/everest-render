#!/usr/bin/env python3
"""Inventory all non-weapon Indie Cross song charts and audio variants."""
from __future__ import annotations
import json
import re
import sys
from pathlib import Path

if len(sys.argv) != 3:
    raise SystemExit("usage: audit_source_content.py ASSETS_DIR OUTPUT_JSON")
root = Path(sys.argv[1])
out = Path(sys.argv[2])
data_dir = root / "data"
songs_dir = root / "songs"
if not data_dir.is_dir() or not songs_dir.is_dir():
    raise SystemExit("expected flattened assets/data and assets/songs directories")

def chart_key(path: Path) -> str:
    stem = path.stem.lower()
    return re.sub(r"[-_.](easy|normal|hard|erect|nightmare|devilish|genocidal|demonic)$", "", stem)

song_names = sorted(p.name for p in songs_dir.iterdir() if p.is_dir())
chart_dirs = sorted(p.name for p in data_dir.iterdir() if p.is_dir())
entries = []
for song in sorted(set(song_names) | set(chart_dirs)):
    folder = data_dir / song
    charts = sorted(p.name for p in folder.glob("*.json")) if folder.is_dir() else []
    audio = songs_dir / song
    inst = (audio / "Inst.ogg").is_file()
    voices = (audio / "Voices.ogg").is_file()
    entries.append({
        "song": song,
        "chart_files": charts,
        "chart_count": len(charts),
        "instrumental_present": inst,
        "vocals_present": voices,
        "audio_files": sorted(p.name for p in audio.iterdir() if p.is_file()) if audio.is_dir() else [],
    })

all_chart_files = sum(e["chart_count"] for e in entries)
missing_audio = [e["song"] for e in entries if not e["instrumental_present"]]
missing_chart = [e["song"] for e in entries if not e["chart_files"]]
report = {
    "source_assets": str(root),
    "song_folders": len(song_names),
    "chart_folders": len(chart_dirs),
    "song_entries": len(entries),
    "total_chart_json_files": all_chart_files,
    "missing_instrumentals": missing_audio,
    "missing_chart_sets": missing_chart,
    "songs": entries,
    "note": "Inventory only; does not claim every chart difficulty or gameplay mechanic is implemented in the Xbox 360 runtime."
}
out.write_text(json.dumps(report, indent=2), encoding="utf-8")
print(json.dumps({k: report[k] for k in ("song_folders","chart_folders","song_entries","total_chart_json_files","missing_instrumentals","missing_chart_sets")}, indent=2))
if missing_audio or missing_chart:
    raise SystemExit("source content inventory found missing expected audio or chart sets")
