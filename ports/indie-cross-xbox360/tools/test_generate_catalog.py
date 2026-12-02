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
