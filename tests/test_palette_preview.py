"""tools/palette_preview.py 的单元测试。"""

from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "palette_preview.py"


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(module)
    return module


palette_preview = load_module("palette_preview", MODULE_PATH)


class PaletteTest(unittest.TestCase):
    def test_rgb565_conversion(self):
        self.assertEqual(palette_preview.rgb565_to_rgb888(0x0000), (0, 0, 0))
        self.assertEqual(palette_preview.rgb565_to_rgb888(0xFFFF), (255, 255, 255))
        self.assertEqual(palette_preview.rgb565_to_rgb888(0xF800), (255, 0, 0))
        self.assertEqual(palette_preview.rgb565_to_rgb888(0x07E0), (0, 255, 0))
        self.assertEqual(palette_preview.rgb565_to_rgb888(0x001F), (0, 0, 255))

    def test_palette_has_64_entries(self):
        palette = palette_preview.load_palette()
        self.assertEqual(len(palette), 64)
        self.assertTrue(all(0 <= value <= 0xFFFF for value in palette))

    def test_plain_render_layout(self):
        palette = palette_preview.load_palette()
        output = palette_preview.render(palette, columns=16, color=False)
        lines = output.splitlines()
        self.assertEqual(len(lines), 4)
        self.assertEqual(len(lines[0].split()), 16)
        self.assertIn(f"{palette[0]:04X}", lines[0])


if __name__ == "__main__":
    unittest.main()
