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

    @property
    def prg_size(self) -> int:
        return self.prg_banks * PRG_BANK_SIZE

    @property
    def chr_size(self) -> int:
        return self.chr_banks * CHR_BANK_SIZE

    @property
    def chr_is_ram(self) -> bool:
        return self.chr_banks == 0

    @property
    def expected_size(self) -> int:
        header = HEADER_SIZE + (TRAINER_SIZE if self.trainer else 0)
        return header + self.prg_size + self.chr_size

    @property
    def supported(self) -> bool:
        return self.mapper in SUPPORTED_MAPPERS


def parse_header(data: bytes, path: str = "<memory>") -> RomInfo:
    if len(data) < HEADER_SIZE:
        raise InesError(f"文件头不完整：只有 {len(data)} 字节，至少需要 {HEADER_SIZE} 字节")
    if data[0:4] != MAGIC:
        raise InesError("魔数不匹配，不是 iNES 镜像（缺少 NES\\x1a）")

    flags6 = data[6]
    flags7 = data[7]
    nes2 = (flags7 & 0x0C) == 0x08
    mapper = ((flags6 >> 4) & 0x0F) | (flags7 & 0xF0)
    if nes2:
        mapper |= (data[8] & 0x0F) << 8

    if flags6 & 0x08:
        mirroring = "four-screen"
    elif flags6 & 0x01:
        mirroring = "vertical"
    else:
        mirroring = "horizontal"

    return RomInfo(
        path=path,
        prg_banks=data[4],
        chr_banks=data[5],
        mapper=mapper,
        mirroring=mirroring,
        battery=bool(flags6 & 0x02),
        trainer=bool(flags6 & 0x04),
        four_screen=bool(flags6 & 0x08),
        nes2=nes2,
        file_size=len(data),
    )


def parse_file(path: Path) -> RomInfo:
    with path.open("rb") as fp:
        header = fp.read(HEADER_SIZE)
    info = parse_header(header, str(path))
    return replace(info, file_size=path.stat().st_size)
