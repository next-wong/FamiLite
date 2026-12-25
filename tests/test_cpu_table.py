"""Static checks for the 6502 opcode table in src/emu/cpu/cpu.cpp."""

from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPU_SOURCE = ROOT / "src" / "emu" / "cpu" / "cpu.cpp"

PUT_RE = re.compile(
    r"put\(\s*0x([0-9A-Fa-f]{2})\s*,\s*(k\w+)\s*,\s*(k\w+)\s*,\s*(\d+)\s*(?:,\s*(true|false))?\s*\)"
)
VALID_MODES = {
    "kImp",
    "kAcc",
    "kImm",
    "kZp",
    "kZpX",
    "kZpY",
    "kAbs",
    "kAbsX",
    "kAbsY",
    "kIndX",
    "kIndY",
    "kRel",
    "kInd",
}
PAGE_CROSS_MODES = {"kAbsX", "kAbsY", "kIndY"}
UNOFFICIAL_OPS = {
    "kNop",
    "kSlo",
    "kRla",
    "kSre",
    "kRra",
    "kSax",
    "kLax",
    "kDcp",
    "kIsc",
    "kAnc",
    "kAlr",
    "kArr",
    "kSbx",
}
MIN_CYCLES = 2
MAX_CYCLES = 8

# Entries from the base instruction table, pinned to (operation, addressing
# mode, base cycles). Covers the 151 official opcodes plus the 0xEB SBC alias.
REFERENCE_TABLE = {
    0x00: ("kBrk", "kImp", 7),
    0x01: ("kOra", "kIndX", 6),
    0x05: ("kOra", "kZp", 3),
    0x06: ("kAsl", "kZp", 5),
    0x08: ("kPhp", "kImp", 3),
    0x09: ("kOra", "kImm", 2),
    0x0A: ("kAsl", "kAcc", 2),
    0x0D: ("kOra", "kAbs", 4),
    0x0E: ("kAsl", "kAbs", 6),
    0x10: ("kBpl", "kRel", 2),
    0x11: ("kOra", "kIndY", 5),
    0x15: ("kOra", "kZpX", 4),
    0x16: ("kAsl", "kZpX", 6),
    0x18: ("kClc", "kImp", 2),
    0x19: ("kOra", "kAbsY", 4),
    0x1D: ("kOra", "kAbsX", 4),
    0x1E: ("kAsl", "kAbsX", 7),
    0x20: ("kJsr", "kAbs", 6),
    0x21: ("kAnd", "kIndX", 6),
    0x24: ("kBit", "kZp", 3),
    0x25: ("kAnd", "kZp", 3),
    0x26: ("kRol", "kZp", 5),
    0x28: ("kPlp", "kImp", 4),
    0x29: ("kAnd", "kImm", 2),
    0x2A: ("kRol", "kAcc", 2),
    0x2C: ("kBit", "kAbs", 4),
    0x2D: ("kAnd", "kAbs", 4),
    0x2E: ("kRol", "kAbs", 6),
    0x30: ("kBmi", "kRel", 2),
    0x31: ("kAnd", "kIndY", 5),
    0x35: ("kAnd", "kZpX", 4),
    0x36: ("kRol", "kZpX", 6),
    0x38: ("kSec", "kImp", 2),
    0x39: ("kAnd", "kAbsY", 4),
    0x3D: ("kAnd", "kAbsX", 4),
    0x3E: ("kRol", "kAbsX", 7),
    0x40: ("kRti", "kImp", 6),
    0x41: ("kEor", "kIndX", 6),
    0x45: ("kEor", "kZp", 3),
    0x46: ("kLsr", "kZp", 5),
    0x48: ("kPha", "kImp", 3),
    0x49: ("kEor", "kImm", 2),
    0x4A: ("kLsr", "kAcc", 2),
    0x4C: ("kJmp", "kAbs", 3),
    0x4D: ("kEor", "kAbs", 4),
    0x4E: ("kLsr", "kAbs", 6),
    0x50: ("kBvc", "kRel", 2),
    0x51: ("kEor", "kIndY", 5),
    0x55: ("kEor", "kZpX", 4),
    0x56: ("kLsr", "kZpX", 6),
    0x58: ("kCli", "kImp", 2),
    0x59: ("kEor", "kAbsY", 4),
    0x5D: ("kEor", "kAbsX", 4),
    0x5E: ("kLsr", "kAbsX", 7),
    0x60: ("kRts", "kImp", 6),
    0x61: ("kAdc", "kIndX", 6),
    0x65: ("kAdc", "kZp", 3),
    0x66: ("kRor", "kZp", 5),
    0x68: ("kPla", "kImp", 4),
    0x69: ("kAdc", "kImm", 2),
    0x6A: ("kRor", "kAcc", 2),
    0x6C: ("kJmp", "kInd", 5),
    0x6D: ("kAdc", "kAbs", 4),
    0x6E: ("kRor", "kAbs", 6),
    0x70: ("kBvs", "kRel", 2),
    0x71: ("kAdc", "kIndY", 5),
    0x75: ("kAdc", "kZpX", 4),
    0x76: ("kRor", "kZpX", 6),
    0x78: ("kSei", "kImp", 2),
    0x79: ("kAdc", "kAbsY", 4),
    0x7D: ("kAdc", "kAbsX", 4),
    0x7E: ("kRor", "kAbsX", 7),
    0x81: ("kSta", "kIndX", 6),
    0x84: ("kSty", "kZp", 3),
    0x85: ("kSta", "kZp", 3),
    0x86: ("kStx", "kZp", 3),
    0x88: ("kDey", "kImp", 2),
    0x8A: ("kTxa", "kImp", 2),
    0x8C: ("kSty", "kAbs", 4),
    0x8D: ("kSta", "kAbs", 4),
    0x8E: ("kStx", "kAbs", 4),
    0x90: ("kBcc", "kRel", 2),
    0x91: ("kSta", "kIndY", 6),
    0x94: ("kSty", "kZpX", 4),
    0x95: ("kSta", "kZpX", 4),
    0x96: ("kStx", "kZpY", 4),
    0x98: ("kTya", "kImp", 2),
    0x99: ("kSta", "kAbsY", 5),
    0x9A: ("kTxs", "kImp", 2),
    0x9D: ("kSta", "kAbsX", 5),
    0xA0: ("kLdy", "kImm", 2),
    0xA1: ("kLda", "kIndX", 6),
    0xA2: ("kLdx", "kImm", 2),
    0xA4: ("kLdy", "kZp", 3),
    0xA5: ("kLda", "kZp", 3),
    0xA6: ("kLdx", "kZp", 3),
    0xA8: ("kTay", "kImp", 2),
    0xA9: ("kLda", "kImm", 2),
    0xAA: ("kTax", "kImp", 2),
    0xAC: ("kLdy", "kAbs", 4),
    0xAD: ("kLda", "kAbs", 4),
    0xAE: ("kLdx", "kAbs", 4),
    0xB0: ("kBcs", "kRel", 2),
    0xB1: ("kLda", "kIndY", 5),
    0xB4: ("kLdy", "kZpX", 4),
    0xB5: ("kLda", "kZpX", 4),
    0xB6: ("kLdx", "kZpY", 4),
    0xB8: ("kClv", "kImp", 2),
    0xB9: ("kLda", "kAbsY", 4),
    0xBA: ("kTsx", "kImp", 2),
    0xBC: ("kLdy", "kAbsX", 4),
    0xBD: ("kLda", "kAbsX", 4),
    0xBE: ("kLdx", "kAbsY", 4),
    0xC0: ("kCpy", "kImm", 2),
    0xC1: ("kCmp", "kIndX", 6),
    0xC4: ("kCpy", "kZp", 3),
    0xC5: ("kCmp", "kZp", 3),
    0xC6: ("kDec", "kZp", 5),
    0xC8: ("kIny", "kImp", 2),
    0xC9: ("kCmp", "kImm", 2),
    0xCA: ("kDex", "kImp", 2),
    0xCC: ("kCpy", "kAbs", 4),
    0xCD: ("kCmp", "kAbs", 4),
    0xCE: ("kDec", "kAbs", 6),
    0xD0: ("kBne", "kRel", 2),
    0xD1: ("kCmp", "kIndY", 5),
    0xD5: ("kCmp", "kZpX", 4),
    0xD6: ("kDec", "kZpX", 6),
    0xD8: ("kCld", "kImp", 2),
    0xD9: ("kCmp", "kAbsY", 4),
    0xDD: ("kCmp", "kAbsX", 4),
    0xDE: ("kDec", "kAbsX", 7),
    0xE0: ("kCpx", "kImm", 2),
    0xE1: ("kSbc", "kIndX", 6),
    0xE4: ("kCpx", "kZp", 3),
    0xE5: ("kSbc", "kZp", 3),
    0xE6: ("kInc", "kZp", 5),
    0xE8: ("kInx", "kImp", 2),
    0xE9: ("kSbc", "kImm", 2),
    0xEA: ("kNop", "kImp", 2),
    0xEB: ("kSbc", "kImm", 2),
    0xEC: ("kCpx", "kAbs", 4),
    0xED: ("kSbc", "kAbs", 4),
    0xEE: ("kInc", "kAbs", 6),
    0xF0: ("kBeq", "kRel", 2),
    0xF1: ("kSbc", "kIndY", 5),
    0xF5: ("kSbc", "kZpX", 4),
    0xF6: ("kInc", "kZpX", 6),
    0xF8: ("kSed", "kImp", 2),
    0xF9: ("kSbc", "kAbsY", 4),
    0xFD: ("kSbc", "kAbsX", 4),
    0xFE: ("kInc", "kAbsX", 7),
}


def parse_table() -> dict[int, tuple[str, str, int, bool]]:
    text = CPU_SOURCE.read_text(encoding="utf-8")
    entries: dict[int, tuple[str, str, int, bool]] = {}
    for match in PUT_RE.finditer(text):
        code = int(match.group(1), 16)
        if code in entries:
            raise AssertionError(f"opcode 0x{code:02X} defined more than once")
        entries[code] = (
            match.group(2),
            match.group(3),
            int(match.group(4)),
            match.group(5) == "true",
        )
    return entries


class CpuTableTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.table = parse_table()

    def test_table_size(self):
        self.assertEqual(len(self.table), 244)

    def test_reference_entries_match(self):
        for code, expected in REFERENCE_TABLE.items():
            with self.subTest(opcode=f"0x{code:02X}"):
                self.assertIn(code, self.table)
                op, mode, cycles, _ = self.table[code]
                self.assertEqual((op, mode, cycles), expected)

    def test_remaining_opcodes_are_unofficial(self):
        for code in range(256):
            if code in REFERENCE_TABLE:
                continue
            with self.subTest(opcode=f"0x{code:02X}"):
                self.assertIn(code, self.table)
                op, _, _, _ = self.table[code]
                self.assertIn(op, UNOFFICIAL_OPS)

    def test_cycles_within_range(self):
        for code, (_, _, cycles, _) in self.table.items():
            with self.subTest(opcode=f"0x{code:02X}"):
                self.assertGreaterEqual(cycles, MIN_CYCLES)
                self.assertLessEqual(cycles, MAX_CYCLES)

    def test_modes_are_known(self):
        for code, (_, mode, _, _) in self.table.items():
            with self.subTest(opcode=f"0x{code:02X}"):
                self.assertIn(mode, VALID_MODES)

    def test_page_cross_only_on_indexed_reads(self):
        for code, (_, mode, _, page_cross) in self.table.items():
            if page_cross:
                with self.subTest(opcode=f"0x{code:02X}"):
                    self.assertIn(mode, PAGE_CROSS_MODES)


if __name__ == "__main__":
    unittest.main()
