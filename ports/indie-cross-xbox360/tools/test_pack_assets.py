import json
import struct
import tempfile
import unittest
from pathlib import Path

import pack_assets


class PackAssetsTests(unittest.TestCase):
    def test_atlas_image_path_repairs_spaces_and_underscores(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "source"
            destination = root / "staged"
            atlas_dir = source / "shared" / "images"
            atlas_dir.mkdir(parents=True)
            pixels = bytes([255, 255, 255, 255]) * 4
            (atlas_dir / "Hero_Sprite.icxrgba").write_bytes(
                b"ICXR" + struct.pack("<II", 2, 2) + pixels
            )
            (atlas_dir / "hero.xml").write_text(
                '<TextureAtlas imagePath="Hero Sprite.icxrgba">'
                '<SubTexture name="idle0000" x="0" y="0" width="2" height="2"/>'
                '</TextureAtlas>',
                encoding="utf-8",
            )

            summary = pack_assets.pack_assets(source, destination)
            staged_xml = destination / "libraries" / "shared" / "assets" / "shared" / "images" / "hero.xml"
            self.assertIn('imagePath="Hero_Sprite.icxrgba"',
                staged_xml.read_text(encoding="utf-8"))
            self.assertEqual(summary["image_references_repaired"], 1)


    def test_atlas_image_path_falls_back_to_matching_xml_basename(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "source"
            destination = root / "staged"
            atlas_dir = source / "shared" / "images"
            atlas_dir.mkdir(parents=True)
            pixels = bytes([255, 255, 255, 255]) * 4
            (atlas_dir / "hero.icxrgba").write_bytes(
                b"ICXR" + struct.pack("<II", 2, 2) + pixels
            )
            (atlas_dir / "hero.xml").write_text(
                '<TextureAtlas imagePath="stale atlas name.icxrgba">'
                '<SubTexture name="idle0000" x="0" y="0" width="2" height="2"/>'
                '</TextureAtlas>',
                encoding="utf-8",
            )

            summary = pack_assets.pack_assets(source, destination)
            staged_xml = destination / "libraries" / "shared" / "assets" / "shared" / "images" / "hero.xml"
            self.assertIn('imagePath="hero.icxrgba"',
                staged_xml.read_text(encoding="utf-8"))
            self.assertEqual(summary["image_references_repaired"], 1)


    def test_oversized_icxr_texture_and_sparrow_frames_scale_together(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "source"
            destination = root / "staged"
            atlas_dir = source / "shared" / "images" / "characters"
            atlas_dir.mkdir(parents=True)
            width, height = 8, 4
            pixels = bytes([127, 80, 30, 255]) * (width * height)
            (atlas_dir / "hero.icxrgba").write_bytes(
                b"ICXR" + struct.pack("<II", width, height) + pixels
            )
            (atlas_dir / "hero.xml").write_text(
                '<TextureAtlas imagePath="hero.icxrgba">'
                '<SubTexture name="idle0000" x="4" y="2" width="4" height="2" '
                'frameX="-2" frameY="-2" frameWidth="8" frameHeight="4"/>'
                '</TextureAtlas>',
                encoding="utf-8",
            )

            original_limit = pack_assets.MAX_TEXTURE_DIMENSION
            pack_assets.MAX_TEXTURE_DIMENSION = 4
            try:
                summary = pack_assets.pack_assets(source, destination)
            finally:
                pack_assets.MAX_TEXTURE_DIMENSION = original_limit

            staged = destination / "libraries" / "shared" / "assets" / "shared" / "images" / "characters"
            texture = (staged / "hero.icxrgba").read_bytes()
            self.assertEqual(struct.unpack_from("<II", texture, 4), (4, 2))
            self.assertEqual(len(texture), 12 + 4 * 2 * 4)

            xml = (staged / "hero.xml").read_text(encoding="utf-8")
            self.assertIn('x="2" y="1" width="2" height="1"', xml)
            self.assertIn('frameX="-1" frameY="-1" frameWidth="4" frameHeight="2"', xml)
            self.assertEqual(summary["textures_resized"], 1)

            manifest = json.loads((destination / "icx360-assets-manifest.json").read_text())
            resized = next(item for item in manifest["files"] if item["path"].endswith("hero.icxrgba"))
            self.assertEqual(resized["source_dimensions"], [8, 4])
            self.assertEqual(resized["staged_dimensions"], [4, 2])
            self.assertTrue(resized["resized"])


if __name__ == "__main__":
    unittest.main()
