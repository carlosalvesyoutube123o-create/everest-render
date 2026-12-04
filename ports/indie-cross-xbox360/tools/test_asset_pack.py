import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from pack_assets import converted_atlas_xml, pack_assets


def tiny_rgba_png() -> bytes:
    raw = bytes((0, 255, 0, 0, 255))
    def chunk(kind: bytes, payload: bytes) -> bytes:
        return (struct.pack(">I", len(payload)) + kind + payload +
                struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff))
    return (b"\x89PNG\r\n\x1a\n" +
            chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b""))


class AssetPackTests(unittest.TestCase):
    def test_atlas_reference_extension(self):
        xml = b'<TextureAtlas imagePath="hero.png"><SubTexture name="idle"/></TextureAtlas>'
        self.assertIn(b'imagePath="hero.icxrgba"', converted_atlas_xml(xml))

    def test_pack_preserves_paths_and_converts_png(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "assets"
            output = root / "staged"
            (source / "images").mkdir(parents=True)
            (source / "images" / "hero.png").write_bytes(tiny_rgba_png())
            (source / "images" / "hero.xml").write_text(
                '<TextureAtlas imagePath="hero.png"/>', encoding="utf-8")
            (source / "preload").mkdir()
            (source / "preload" / "chart.json").write_text('{"song":{}}', encoding="utf-8")

            summary = pack_assets(source, output)
            self.assertEqual(summary["png_converted"], 1)
            self.assertTrue((output / "assets" / "images" / "hero.icxrgba").is_file())
            self.assertTrue((output / "assets" / "chart.json").is_file())
            self.assertIn(b"hero.icxrgba", (output / "assets" / "images" / "hero.xml").read_bytes())
            self.assertTrue((output / "icx360-assets-manifest.json").is_file())



    def test_openfl_libraries_map_to_console_paths(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            source = root / "assets"
            output = root / "staged"
            (source / "preload" / "data").mkdir(parents=True)
            (source / "preload" / "data" / "chart.json").write_text("{}", encoding="utf-8")
            (source / "songs" / "tutorial").mkdir(parents=True)
            (source / "songs" / "tutorial" / "Inst.ogg").write_bytes(b"ogg")
            (source / "cup" / "images").mkdir(parents=True)
            (source / "cup" / "images" / "hero.png").write_bytes(tiny_rgba_png())
            (source / "videos").mkdir()
            (source / "videos" / "intro.mp4").write_bytes(b"video")
            (source / "compileData").mkdir()
            (source / "compileData" / "windows-only.dll").write_bytes(b"skip")

            summary = pack_assets(source, output)
            self.assertTrue((output / "assets" / "data" / "chart.json").is_file())
            self.assertTrue((output / "libraries" / "songs" / "assets" / "songs" / "tutorial" / "Inst.ogg").is_file())
            self.assertTrue((output / "libraries" / "cup" / "assets" / "cup" / "images" / "hero.icxrgba").is_file())
            self.assertTrue((output / "assets" / "videos" / "intro.mp4").is_file())
            self.assertFalse((output / "assets" / "compileData" / "windows-only.dll").exists())
            self.assertGreaterEqual(summary["files_skipped"], 1)

if __name__ == "__main__":
    unittest.main()
