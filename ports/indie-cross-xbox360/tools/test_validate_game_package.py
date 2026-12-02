import json
import struct
import tempfile
import unittest
from pathlib import Path

from validate_game_package import validate_package


class ValidateGamePackageTests(unittest.TestCase):
    def test_valid_package_checks_manifest_catalog_and_texture(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            chart = root / "assets" / "data" / "sample" / "sample-hard.json"
            instrumental = root / "libraries" / "songs" / "assets" / "songs" / "sample" / "Inst.ogg"
            vocals = root / "libraries" / "songs" / "assets" / "songs" / "sample" / "Voices.ogg"
            texture = root / "assets" / "images" / "tiny.icxrgba"
            atlas_xml = root / "assets" / "images" / "tiny.xml"
            catalog = root / "assets" / "data" / "icx360_catalog.txt"
            for path in (chart, instrumental, vocals, texture, atlas_xml, catalog):
                path.parent.mkdir(parents=True, exist_ok=True)
            chart.write_text('{"song":{"notes":[]}}', encoding="utf-8")
            instrumental.write_bytes(b"ogg")
            vocals.write_bytes(b"ogg")
            texture.write_bytes(b"ICXR" + struct.pack("<II", 2, 2) + bytes(16))
            atlas_xml.write_text('<TextureAtlas imagePath="tiny.icxrgba"/>', encoding="utf-8")
            catalog.write_text(
                "# test catalog\nsample [HARD]|data/sample/sample-hard.json|sample/Inst.ogg|sample/Voices.ogg\n",
                encoding="utf-8",
            )
            xex = root / "indie_cross_xbox360.xex"
            xex.write_bytes(b"xex")
            files = [
                "assets/data/sample/sample-hard.json",
                "libraries/songs/assets/songs/sample/Inst.ogg",
                "libraries/songs/assets/songs/sample/Voices.ogg",
                "assets/images/tiny.icxrgba",
                "assets/images/tiny.xml",
            ]
            (root / "icx360-assets-manifest.json").write_text(
                json.dumps({"files": [{"path": item} for item in files]}),
                encoding="utf-8",
            )

            summary = validate_package(root)
            self.assertEqual(summary["manifest_files_checked"], 5)
            self.assertEqual(summary["catalog_entries"], 1)
            self.assertEqual(summary["textures_checked"], 1)
            self.assertEqual(summary["atlas_references_checked"], 1)
            self.assertEqual(summary["missing_files"], 0)

    def test_rejects_missing_atlas_image_reference(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            images = root / "assets" / "images"
            data = root / "assets" / "data"
            images.mkdir(parents=True)
            data.mkdir(parents=True)
            (images / "broken.xml").write_text(
                '<TextureAtlas imagePath="missing.icxrgba"/>', encoding="utf-8"
            )
            (data / "icx360_catalog.txt").write_text("# empty\\n", encoding="utf-8")
            (root / "icx360-assets-manifest.json").write_text(
                '{"files":[]}', encoding="utf-8"
            )
            with self.assertRaisesRegex(ValueError, "missing atlas image referenced"):
                validate_package(root, require_xex=False)

    def test_rejects_catalog_with_literal_backslash_n(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            (root / "assets" / "data").mkdir(parents=True)
            (root / "assets" / "data" / "icx360_catalog.txt").write_text(
                "# broken catalog\\nSong|data/song.json|song/Inst.ogg|",
                encoding="utf-8",
            )
            (root / "icx360-assets-manifest.json").write_text('{"files":[]}', encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "literal backslash-n"):
                validate_package(root, require_xex=False)


if __name__ == "__main__":
    unittest.main()
