"""tools/ines_info.py 的单元测试。在仓库根目录执行:

    python -m unittest discover -s tests -v
"""

from __future__ import annotations

import importlib.util
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "ines_info.py"


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    spec.loader.exec_module(module)
    return module


ines_info = load_module("ines_info", MODULE_PATH)


def make_header(prg=2, chr_=1, mapper=0, vertical=True, battery=False,
                trainer=False, four_screen=False, nes2=False, mapper_hi=0):
    flags6 = ((mapper & 0x0F) << 4)
    flags6 |= 0x01 if vertical else 0x00
    flags6 |= 0x02 if battery else 0x00
    flags6 |= 0x04 if trainer else 0x00
    flags6 |= 0x08 if four_screen else 0x00
    flags7 = mapper & 0xF0
    flags7 |= 0x08 if nes2 else 0x00
    tail = bytes([mapper_hi & 0x0F]) + bytes(7)
    return b"NES\x1a" + bytes([prg, chr_, flags6, flags7]) + tail


class ParseHeaderTest(unittest.TestCase):
    def test_nrom_vertical(self):
        info = ines_info.parse_header(make_header())
        self.assertEqual(info.prg_banks, 2)
        self.assertEqual(info.chr_banks, 1)
        self.assertEqual(info.mapper, 0)
        self.assertEqual(info.mirroring, "vertical")
        self.assertFalse(info.battery)
        self.assertFalse(info.nes2)
        self.assertTrue(info.supported)

    def test_horizontal_mirroring(self):
        info = ines_info.parse_header(make_header(vertical=False))
        self.assertEqual(info.mirroring, "horizontal")

    def test_four_screen_wins(self):
        info = ines_info.parse_header(make_header(vertical=True, four_screen=True))
        self.assertEqual(info.mirroring, "four-screen")
        self.assertTrue(info.four_screen)

    def test_mmc1_battery(self):
        info = ines_info.parse_header(make_header(prg=8, chr_=0, mapper=1, battery=True))
        self.assertEqual(info.mapper, 1)
        self.assertTrue(info.battery)
        self.assertTrue(info.chr_is_ram)
        self.assertEqual(info.chr_size, 0)
        self.assertTrue(info.supported)
