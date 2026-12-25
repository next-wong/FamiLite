#!/usr/bin/env python3
"""解析 iNES / NES 2.0 文件头，输出 Mapper、容量、镜像与存档信息。

用法:
    python tools/ines_info.py roms/mario.nes [more.nes ...]
    python tools/ines_info.py roms/            # 递归扫描目录下的 .nes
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
    prg_banks = data[4]
    chr_banks = data[5]
    if nes2:
        mapper |= (data[8] & 0x0F) << 8
        # NES 2.0 keeps the upper four bits of each bank count in byte 9.
        prg_banks |= (data[9] & 0x0F) << 8
        chr_banks |= (data[9] >> 4) << 8

    if flags6 & 0x08:
        mirroring = "four-screen"
    elif flags6 & 0x01:
        mirroring = "vertical"
    else:
        mirroring = "horizontal"

    return RomInfo(
        path=path,
        prg_banks=prg_banks,
        chr_banks=chr_banks,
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


def format_info(info: RomInfo) -> str:
    lines = [
        f"文件      : {info.path}",
        f"格式      : {'NES 2.0' if info.nes2 else 'iNES'}",
        f"Mapper    : {info.mapper}（{'支持' if info.supported else '不支持'}）",
        f"PRG ROM   : {info.prg_size} 字节（{info.prg_banks} × 16KB）",
        f"CHR       : {'CHR-RAM 8KB' if info.chr_is_ram else f'{info.chr_size} 字节（{info.chr_banks} × 8KB）'}",
        f"镜像      : {info.mirroring}",
        f"电池存档  : {'有' if info.battery else '无'}",
        f"Trainer   : {'有' if info.trainer else '无'}",
        f"文件大小  : {info.file_size} 字节（按文件头推算应为 {info.expected_size} 字节）",
    ]
    if info.file_size != info.expected_size:
        lines.append("警告      : 文件大小与文件头不一致，可能被截断或包含额外数据")
    return "\n".join(lines)


def expand_paths(paths: list[Path]) -> list[Path]:
    """把命令行传入的路径展开成 ROM 列表，目录会递归收集其中的 .nes 文件。"""
    result: list[Path] = []
    for path in paths:
        if path.is_dir():
            found = [p for p in path.rglob("*") if p.is_file() and p.suffix.lower() == ".nes"]
            result.extend(sorted(found))
        else:
            result.append(path)
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="查看 iNES ROM 的头部信息")
    parser.add_argument("roms", nargs="+", type=Path,
                        help="一个或多个 .nes 文件，或包含 ROM 的目录")
    args = parser.parse_args(argv)

    exit_code = 0
    for index, path in enumerate(expand_paths(args.roms)):
        if index:
            print()
        try:
            info = parse_file(path)
        except (OSError, InesError) as exc:
            print(f"{path}: {exc}", file=sys.stderr)
            exit_code = 1
            continue
        print(format_info(info))
    return exit_code


if __name__ == "__main__":
    raise SystemExit(main())
