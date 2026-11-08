#!/usr/bin/env python3
"""解析 iNES / NES 2.0 文件头，输出 Mapper、容量、镜像与存档信息。

用法:
    python tools/ines_info.py roms/mario.nes [more.nes ...]
"""

from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass, replace
from pathlib import Path

HEADER_SIZE = 16
PRG_BANK_SIZE = 16384
CHR_BANK_SIZE = 8192
TRAINER_SIZE = 512
SUPPORTED_MAPPERS = (0, 1, 2, 3, 7)
MAGIC = b"NES\x1a"


class InesError(ValueError):
    """文件不是合法的 iNES / NES 2.0 镜像。"""


@dataclass(frozen=True)
class RomInfo:
    path: str
    prg_banks: int
    chr_banks: int
    mapper: int
    mirroring: str
    battery: bool
    trainer: bool
    four_screen: bool
    nes2: bool
    file_size: int
