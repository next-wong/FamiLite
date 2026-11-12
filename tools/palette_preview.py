#!/usr/bin/env python3
"""把固件里的 2C02 RGB565 调色板渲染成终端色块，方便核对颜色。

用法:
    python tools/palette_preview.py [--columns 16] [--no-color]
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PALETTE_SOURCE = ROOT / "src" / "emu" / "palette" / "palette.cpp"
TABLE_RE = re.compile(r"kPalette565\s*\[\s*64\s*\]\s*=\s*\{(?P<body>.*?)\};", re.S)
ENTRY_RE = re.compile(r"0x([0-9A-Fa-f]{4})")
RESET = "\x1b[0m"


def load_palette(path: Path = PALETTE_SOURCE) -> list[int]:
    text = path.read_text(encoding="utf-8")
    match = TABLE_RE.search(text)
    if match is None:
        raise ValueError(f"{path} 中找不到 kPalette565[64] 定义")
    values = [int(raw, 16) for raw in ENTRY_RE.findall(match.group("body"))]
    if len(values) != 64:
        raise ValueError(f"调色板应有 64 项，实际解析到 {len(values)} 项")
    return values
