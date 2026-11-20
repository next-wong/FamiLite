"""工程结构与板级配置的静态自检。"""

from __future__ import annotations

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hpp"}
LOCAL_INCLUDE_RE = re.compile(r'^\s*#include\s+"([^"]+)"', re.M)

# ESP32-S3 实际可用的 GPIO 编号（22~25 不存在）
VALID_GPIO = set(range(0, 22)) | set(range(26, 49))

EXPECTED_PINS = {
    "kLcdSck", "kLcdMosi", "kLcdCs", "kLcdDc", "kLcdRst",
    "kSdSck", "kSdMosi", "kSdMiso", "kSdCs",
    "kAudioBclk", "kAudioLrc", "kAudioData",
    "kKeyUp", "kKeyDown", "kKeyLeft", "kKeyRight",
    "kKeyA", "kKeyB", "kKeyStart", "kKeySelect",
}


def source_files() -> list[Path]:
    return [p for p in (ROOT / "src").rglob("*")
            if p.is_file() and p.suffix in SOURCE_SUFFIXES]


class SourceHygieneTest(unittest.TestCase):
    def test_headers_use_pragma_once(self):
        headers = [p for p in (ROOT / "src").rglob("*.h")]
        headers += list((ROOT / "include").glob("*.h"))
        headers += list((ROOT / "examples").rglob("*.h"))
        self.assertTrue(headers)
        for header in headers:
            with self.subTest(header=str(header.relative_to(ROOT))):
                first_line = header.read_text(encoding="utf-8").splitlines()[0].strip()
                self.assertEqual(first_line, "#pragma once")
