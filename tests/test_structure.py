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

    def test_local_includes_resolve(self):
        for path in source_files():
            text = path.read_text(encoding="utf-8")
            for target in LOCAL_INCLUDE_RE.findall(text):
                with self.subTest(file=str(path.relative_to(ROOT)), include=target):
                    candidate = (path.parent / target).resolve()
                    self.assertTrue(candidate.is_file(), f"找不到头文件 {candidate}")

    def test_no_duplicate_include(self):
        for path in source_files():
            text = path.read_text(encoding="utf-8")
            lines = [line.strip() for line in text.splitlines()
                     if line.strip().startswith("#include")]
            duplicates = {line for line in lines if lines.count(line) > 1}
            with self.subTest(file=str(path.relative_to(ROOT))):
                self.assertFalse(duplicates, f"重复包含: {duplicates}")


class BoardProfileTest(unittest.TestCase):
    def setUp(self):
        self.text = (ROOT / "include" / "board_profile.h").read_text(encoding="utf-8")
        self.pins = {name: int(value) for name, value in
                     re.findall(r"constexpr\s+int\s+(k\w+)\s*=\s*(\d+)\s*;", self.text)
                     if name in EXPECTED_PINS}

    def test_all_pins_defined(self):
        self.assertEqual(set(self.pins), EXPECTED_PINS)

    def test_pins_unique(self):
        values = list(self.pins.values())
        self.assertEqual(len(values), len(set(values)), "存在重复分配的 GPIO")

    def test_pins_exist_on_esp32s3(self):
        for name, value in self.pins.items():
            with self.subTest(pin=name):
                self.assertIn(value, VALID_GPIO)

    def test_panel_geometry(self):
        width = int(re.search(r"kPanelWidth\s*=\s*(\d+)", self.text).group(1))
        game_width = int(re.search(r"kGameWidth\s*=\s*(\d+)", self.text).group(1))
        offset = int(re.search(r"kGameX\s*=\s*\(kPanelWidth\s*-\s*kGameWidth\)\s*/\s*(\d+)", self.text).group(1))
        self.assertEqual(offset, 2)
        self.assertEqual((width - game_width) % 2, 0)


class RepositoryLayoutTest(unittest.TestCase):
    TOP_LEVEL_FOLDERS = 10

    def top_level_dirs(self) -> list[Path]:
        return sorted(p for p in ROOT.iterdir()
                      if p.is_dir() and p.name not in {".git", ".pio"})

    def test_top_level_folder_count(self):
        dirs = self.top_level_dirs()
        self.assertEqual(len(dirs), self.TOP_LEVEL_FOLDERS,
                         f"顶层目录数量应为 {self.TOP_LEVEL_FOLDERS}，实际为 {[d.name for d in dirs]}")

    def test_readme_mentions_every_top_level_folder(self):
        readme = (ROOT / "README.md").read_text(encoding="utf-8")
        for directory in self.top_level_dirs():
            with self.subTest(folder=directory.name):
                self.assertIn(directory.name, readme)

    def test_every_folder_has_tracked_content(self):
        for directory in self.top_level_dirs():
            with self.subTest(folder=directory.name):
                files = [p for p in directory.rglob("*") if p.is_file()]
                self.assertTrue(files, f"{directory.name} 是空目录，git 不会跟踪")


if __name__ == "__main__":
    unittest.main()
