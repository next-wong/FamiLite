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


def rgb565_to_rgb888(value: int) -> tuple[int, int, int]:
    red = (value >> 11) & 0x1F
    green = (value >> 5) & 0x3F
    blue = value & 0x1F
    return ((red << 3) | (red >> 2),
            (green << 2) | (green >> 4),
            (blue << 3) | (blue >> 2))


def render(palette: list[int], columns: int = 16, color: bool = True) -> str:
    rows = []
    for start in range(0, len(palette), columns):
        chunk = palette[start:start + columns]
        cells = []
        for value in chunk:
            if color:
                red, green, blue = rgb565_to_rgb888(value)
                cells.append(f"\x1b[48;2;{red};{green};{blue}m  {RESET}")
            else:
                cells.append(f"{value:04X}")
        rows.append(" ".join(cells))
    return "\n".join(rows)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="在终端预览 RGB565 调色板")
    parser.add_argument("--columns", type=int, default=16, help="每行显示的色块数")
    parser.add_argument("--no-color", action="store_true", help="只输出十六进制值")
    args = parser.parse_args(argv)

    if args.columns <= 0:
        parser.error("--columns 必须为正整数")

    palette = load_palette()
    print(render(palette, args.columns, not args.no_color))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
