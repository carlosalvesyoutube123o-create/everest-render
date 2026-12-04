import re
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "assets" / "preload" / "data" / "icx360_catalog.txt"


class CatalogManifestTests(unittest.TestCase):
    def test_manifest_has_real_lines_and_all_47_charts(self):
        text = MANIFEST.read_text(encoding="utf-8")
        self.assertNotIn(chr(92) + "n", text)
        lines = [line for line in text.splitlines() if line and not line.startswith("#")]
        self.assertEqual(len(lines), 47)
        self.assertEqual(len(lines), len(set(line.split("|")[1] for line in lines)))

    def test_difficulty_labels_match_chart_filenames(self):
        text = MANIFEST.read_text(encoding="utf-8")
        suffix = re.compile(r"[-_.](easy|normal|hard|erect|nightmare|devilish|genocidal|demonic)$", re.I)
        for line in text.splitlines():
            if not line or line.startswith("#"):
                continue
            fields = line.split("|")
            self.assertEqual(len(fields), 4, line)
            display, chart, instrumental, vocals = fields
            stem = Path(chart).stem
            match = suffix.search(stem)
            expected = match.group(1).upper() if match else "DEFAULT"
            self.assertTrue(display.endswith(f"[{expected}]"), line)
            self.assertTrue(chart.startswith("data/"))
            self.assertTrue(instrumental.endswith(".ogg"))
            self.assertTrue(vocals == "" or vocals.endswith(".ogg"))

    def test_last_reel_easy_uses_matching_audio(self):
        text = MANIFEST.read_text(encoding="utf-8")
        row = next(line for line in text.splitlines() if "last-reel-easy.json" in line)
        self.assertIn("last-reel/Inst-easy.ogg|last-reel/Voices-easy.ogg", row)


if __name__ == "__main__":
    unittest.main()
