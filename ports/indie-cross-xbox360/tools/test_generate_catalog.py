import tempfile
import unittest
from pathlib import Path

from generate_catalog import generate


class GenerateCatalogTests(unittest.TestCase):
    def test_generates_each_chart_difficulty_with_matching_audio(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            assets = root / "assets"
            output = root / "stage" / "catalog.txt"
            chart_dir = assets / "data" / "sample-song"
            audio_dir = assets / "songs" / "sample-song"
            chart_dir.mkdir(parents=True)
            audio_dir.mkdir(parents=True)
            (audio_dir / "Inst.ogg").write_bytes(b"ogg")
            (audio_dir / "Voices.ogg").write_bytes(b"ogg")
            (chart_dir / "sample-song-easy.json").write_text(
                '{"song":{"notes":[]}}', encoding="utf-8")
            (chart_dir / "sample-song-hard.json").write_text(
                '{"song":{"notes":[]}}', encoding="utf-8")
            (chart_dir / "not-a-chart.json").write_text(
                '{"dialogue":[]}', encoding="utf-8")

            rows = generate(assets, output)
            self.assertEqual(len(rows), 2)
            self.assertIn("sample-song [EASY]|data/sample-song/sample-song-easy.json", rows[0])
            self.assertTrue(any("[HARD]" in row for row in rows))
            self.assertEqual(len(output.read_text(encoding="utf-8").splitlines()), 3)

    def test_prefers_difficulty_specific_audio_when_available(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            assets = root / "assets"
            output = root / "catalog.txt"
            chart_dir = assets / "data" / "last-reel"
            audio_dir = assets / "songs" / "last-reel"
            chart_dir.mkdir(parents=True)
            audio_dir.mkdir(parents=True)
            (audio_dir / "Inst.ogg").write_bytes(b"base-inst")
            (audio_dir / "Voices.ogg").write_bytes(b"base-voices")
            (audio_dir / "Inst-easy.ogg").write_bytes(b"easy-inst")
            (audio_dir / "Voices-easy.ogg").write_bytes(b"easy-voices")
            (chart_dir / "last-reel-easy.json").write_text(
                '{"song":{"notes":[]}}', encoding="utf-8")
            (chart_dir / "last-reel-hard.json").write_text(
                '{"song":{"notes":[]}}', encoding="utf-8")

            rows = generate(assets, output)
            easy = next(row for row in rows if "[EASY]" in row)
            hard = next(row for row in rows if "[HARD]" in row)
            self.assertIn("last-reel/Inst-easy.ogg|last-reel/Voices-easy.ogg", easy)
            self.assertIn("last-reel/Inst.ogg|last-reel/Voices.ogg", hard)

    def test_omits_missing_instrumental_and_missing_vocals(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            assets = root / "assets"
            output = root / "catalog.txt"
            chart_dir = assets / "data" / "no-voice"
            audio_dir = assets / "songs" / "no-voice"
            chart_dir.mkdir(parents=True)
            audio_dir.mkdir(parents=True)
            (audio_dir / "Inst.ogg").write_bytes(b"ogg")
            (chart_dir / "no-voice-hard.json").write_text(
                '{"song":{"notes":[]}}', encoding="utf-8")
            rows = generate(assets, output)
            self.assertEqual(len(rows), 1)
            self.assertTrue(rows[0].endswith("no-voice/Inst.ogg|"))

if __name__ == "__main__":
    unittest.main()
