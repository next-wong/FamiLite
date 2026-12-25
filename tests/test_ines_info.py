"""tools/ines_info.py 的单元测试。在仓库根目录执行:

    python -m unittest discover -s tests -v
"""

from __future__ import annotations

import importlib.util
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE_PATH = ROOT / "tools" / "ines_info.py"


def load_module(name: str, path: Path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    assert spec.loader is not None
    # dataclasses 需要能在 sys.modules 中找到所属模块
    sys.modules[name] = module
    spec.loader.exec_module(module)
    return module


ines_info = load_module("ines_info", MODULE_PATH)


def make_header(prg=2, chr_=1, mapper=0, vertical=True, battery=False,
                trainer=False, four_screen=False, nes2=False, mapper_hi=0,
                size_hi=0):
    flags6 = ((mapper & 0x0F) << 4)
    flags6 |= 0x01 if vertical else 0x00
    flags6 |= 0x02 if battery else 0x00
    flags6 |= 0x04 if trainer else 0x00
    flags6 |= 0x08 if four_screen else 0x00
    flags7 = mapper & 0xF0
    flags7 |= 0x08 if nes2 else 0x00
    tail = bytes([mapper_hi & 0x0F, size_hi & 0xFF]) + bytes(6)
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

    def test_uxrom_and_cnrom_and_axrom(self):
        for mapper in (2, 3, 7):
            info = ines_info.parse_header(make_header(mapper=mapper))
            self.assertEqual(info.mapper, mapper)
            self.assertTrue(info.supported)

    def test_unsupported_mapper(self):
        info = ines_info.parse_header(make_header(mapper=4))
        self.assertEqual(info.mapper, 4)
        self.assertFalse(info.supported)

    def test_high_mapper_nibble(self):
        info = ines_info.parse_header(make_header(mapper=0x52))
        self.assertEqual(info.mapper, 0x52)

    def test_nes2_extra_mapper_bits(self):
        info = ines_info.parse_header(make_header(mapper=0x05, nes2=True, mapper_hi=0x01))
        self.assertTrue(info.nes2)
        self.assertEqual(info.mapper, 0x105)

    def test_nes2_extended_bank_counts(self):
        info = ines_info.parse_header(make_header(prg=2, chr_=1, nes2=True, size_hi=0x21))
        self.assertEqual(info.prg_banks, 2 + (1 << 8))
        self.assertEqual(info.chr_banks, 1 + (2 << 8))
        self.assertEqual(info.prg_size, info.prg_banks * 16384)
        self.assertEqual(info.chr_size, info.chr_banks * 8192)
        self.assertEqual(info.expected_size,
                         16 + info.prg_size + info.chr_size)

    def test_ines1_ignores_size_high_byte(self):
        info = ines_info.parse_header(make_header(prg=2, chr_=1, nes2=False, size_hi=0xFF))
        self.assertFalse(info.nes2)
        self.assertEqual(info.prg_banks, 2)
        self.assertEqual(info.chr_banks, 1)

    def test_trainer_offsets_sizes(self):
        info = ines_info.parse_header(make_header(prg=1, chr_=1, trainer=True))
        self.assertTrue(info.trainer)
        self.assertEqual(info.prg_size, 16384)
        self.assertEqual(info.chr_size, 8192)
        self.assertEqual(info.expected_size, 16 + 512 + 16384 + 8192)

    def test_rejects_bad_magic(self):
        with self.assertRaises(ines_info.InesError):
            ines_info.parse_header(b"UNIF" + bytes(12))

    def test_rejects_truncated_header(self):
        with self.assertRaises(ines_info.InesError):
            ines_info.parse_header(b"NES\x1a" + bytes(6))


class ExpandPathsTest(unittest.TestCase):
    def test_directory_is_scanned_recursively(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "roms").mkdir()
            (root / "roms" / "b.nes").write_bytes(b"")
            (root / "roms" / "a.nes").write_bytes(b"")
            (root / "roms" / "notes.txt").write_text("not a rom", encoding="utf-8")
            (root / "top.nes").write_bytes(b"")
            files = ines_info.expand_paths([root])
            self.assertEqual(sorted(p.name for p in files), ["a.nes", "b.nes", "top.nes"])

    def test_file_paths_pass_through(self):
        with tempfile.TemporaryDirectory() as tmp:
            rom = Path(tmp) / "game.nes"
            rom.write_bytes(b"")
            self.assertEqual(ines_info.expand_paths([rom]), [rom])

    def test_empty_directory_returns_nothing(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.assertEqual(ines_info.expand_paths([Path(tmp)]), [])


if __name__ == "__main__":
    unittest.main()
