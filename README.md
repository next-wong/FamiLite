# FamiLite

![FamiLite](assets/banner.svg)

[![ci](https://github.com/next-wong/FamiLite/actions/workflows/ci.yml/badge.svg)](https://github.com/next-wong/FamiLite/actions/workflows/ci.yml)
[![license](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![platform](https://img.shields.io/badge/platform-ESP32--S3-e60012.svg)](platformio.ini)

面向 ESP32-S3 的便携式红白机（NES/Famicom）模拟器固件。工程完全由 C/C++ 重新实现，包含独立的 6502 CPU、PPU、APU、卡带 Mapper、ST7789 显示驱动、I2S 音频输出、SD 卡 ROM 浏览器与按键菜单。界面全部由代码绘制，不依赖任何图片资源。

## 功能概览

- **6502 CPU**：完整官方指令集，并支持常见非官方指令（LAX/SAX/DCP/ISC/SLO/RLA/SRE/RRA 等）。
- **PPU**：256×240 输出，背景与精灵渲染、滚动、8×8/8×16 精灵、精灵 0 命中、VBlank/NMI。
- **APU**：双脉冲波、三角波、噪声通道，支持帧序列、长度计数、包络、扫频与帧 IRQ，输出 16 kHz 单声道混音。
- **卡带**：解析 iNES 文件，支持 Mapper 0（NROM）、1（MMC1）、2（UxROM）、3（CNROM）、7（AxROM）。
- **存储**：从 SD 卡根目录或 `/roms` 目录读取 `.nes` 文件，支持电池存档（同名 `.sav`）。
- **显示**：ST7789 横向 280×240，SPI 80 MHz，游戏画面居中显示。
- **音频**：MAX98357A 等 I2S 功放，16 kHz、16 位立体声输出，独立后台任务播放。
- **交互**：8 个独立按键；文本菜单浏览 ROM、音量调节（掉电保存）、启动画面与错误提示。

## 硬件接线

引脚定义集中在 [`include/board_profile.h`](include/board_profile.h)，可按实际接线修改。完整说明与物料清单见 [hardware/wiring.md](hardware/wiring.md)、[hardware/bom.md](hardware/bom.md)。

### ST7789 显示（SPI2）

| 屏幕引脚 | ESP32-S3 GPIO |
| --- | --- |
| SCL / SCK | 12 |
| SDA / MOSI | 11 |
| CS | 10 |
| DC | 15 |
| RST | 9 |
| VCC | 3.3V |
| GND | GND |

### Micro SD 卡座（SPI3）

| SD 引脚 | ESP32-S3 GPIO |
| --- | --- |
| SCK | 42 |
| MOSI | 2 |
| MISO | 1 |
| CS | 41 |
| VCC | 3.3V |
| GND | GND |

### I2S 功放

| 功放引脚 | ESP32-S3 GPIO |
| --- | --- |
| BCLK | 5 |
| LRC | 6 |
| DIN | 4 |
| VIN | 3.3V / 5V |
| GND | GND |

### 按键

按键一端接对应 GPIO，另一端接 GND；固件启用内部上拉，按下为低电平。

| 按键 | ESP32-S3 GPIO |
| --- | --- |
| UP | 13 |
| DOWN | 14 |
| LEFT | 8 |
| RIGHT | 17 |
| A | 45 |
| B | 21 |
| START | 47 |
| SELECT | 39 |

## 目录结构

```text
FamiLite/
├── .github/                      CI 工作流、issue 模板与 PR 模板
├── assets/                       Logo 与 README 横幅（SVG）
├── docs/                         架构、构建、FAQ 与更新记录
├── examples/                     自定义板级配置与 PlatformIO 环境示例
├── hardware/                     物料清单与接线说明
├── include/
│   └── board_profile.h           引脚、分辨率与音频参数
├── scripts/                      编译 / 烧录脚本（PowerShell 与 bash）
├── src/
│   ├── main.cpp                  程序入口
│   ├── app/
│   │   └── shell.{h,cpp}         启动流程、菜单调度、游戏主循环
│   ├── common/
│   │   ├── keys.h                内部按键位定义
│   │   └── memory.h              PSRAM 优先的大块内存分配
│   ├── emu/
│   │   ├── cpu/cpu.{h,cpp}       6502 指令表与解释器
│   │   ├── ppu/ppu.{h,cpp}       2C02 图形单元（逐行渲染）
│   │   ├── apu/apu.{h,cpp}       音频单元与采样混音
│   │   ├── cart/cart.{h,cpp}     iNES 解析与 Mapper
│   │   ├── palette/palette.{h,cpp}  RGB565 调色板
│   │   └── system/system.{h,cpp}  总线、内存映射、手柄与帧循环
│   ├── hal/
│   │   ├── lcd.{h,cpp}           ST7789 面板驱动
│   │   ├── pad.{h,cpp}           按键扫描
│   │   ├── audio_out.{h,cpp}     I2S 输出与环形缓冲
│   │   └── rom_store.{h,cpp}     SD 挂载、ROM 列表与存档
│   └── ui/
│       ├── font.{h,cpp}          3×5 点阵字库
│       ├── canvas.{h,cpp}        RGB565 菜单画布
│       └── menu.{h,cpp}          列表、音量、启动与错误界面
├── tests/                        宿主侧自检（unittest）
├── tools/                        iNES 解析与调色板预览脚本
├── platformio.ini
├── LICENSE
└── README.md
```

## 构建与烧录

使用 PlatformIO：

```bash
pio run -t upload
pio device monitor -b 115200
```

也可以使用脚本：

```powershell
.\scripts\build.ps1          # 仅编译
.\scripts\flash.ps1 -Monitor # 编译、烧录并打开串口监视
```

说明：

- 工程默认使用 `esp32-s3-devkitc-1` 与 `qio_opi` PSRAM 配置。若开发板为 Quad PSRAM 或其他型号，请参考 [docs/build.md](docs/build.md) 与 `examples/platformio_override.ini` 调整 `board` 与 `board_build.arduino.memory_type`。
- ROM 文件、视频帧缓冲与菜单画布优先分配到 PSRAM；没有 PSRAM 时自动退回内部堆，但部分较大 ROM 可能无法加载。
- 也可将 `src`、`include` 目录加入 Arduino IDE 工程，需要安装 ESP32 Arduino 核心 2.x（使用 legacy I2S 驱动）。

## 宿主侧工具与自检

```bash
python tools/ines_info.py roms/mario.nes     # 查看 Mapper、容量、镜像与存档标记
python tools/palette_preview.py              # 在终端预览 64 色调色板
python -m unittest discover -s tests -v      # 目录结构、引脚冲突、工具脚本自检
```

`tests/` 不依赖 ESP32 工具链，CI 会在每次 push / PR 时自动运行。

## SD 卡与 ROM

1. 将 Micro SD 卡格式化为 FAT32。
2. 将 `.nes` 文件放在根目录或 `/roms` 目录。
3. 电池存档会自动写入 ROM 同目录的同名 `.sav` 文件。

## 操作说明

菜单：

| 按键 | 功能 |
| --- | --- |
| UP / DOWN | 移动选择（支持长按连发） |
| A | 进入所选游戏 |
| B | 翻页 |
| SELECT | 打开音量设置；设置内 UP/DOWN 调节，A/B 返回 |

游戏中：

| 按键 | 功能 |
| --- | --- |
| UP / DOWN / LEFT / RIGHT | 方向键 |
| A / B | A / B 键 |
| START / SELECT | 开始 / 选择 |
| SELECT + START 同时按住约 0.7 秒 | 退出游戏并返回菜单（会先保存电池存档） |

## 文档

- [架构说明](docs/architecture.md)：分层、数据流、内存映射与关键模块。
- [构建与烧录](docs/build.md)：环境准备、开发板差异与常见问题。
- [常见问题](docs/faq.md)：Mapper 支持、存档、PSRAM 与自定义接线。
- [更新记录](docs/changelog.md)：各阶段节点。
- [硬件接线](hardware/wiring.md) / [物料清单](hardware/bom.md)。

## 已知限制

- 未实现 Mapper 4（MMC3）等更复杂的扩展芯片；遇到不支持的 Mapper 会给出提示并返回菜单。
- 音频仅包含脉冲、三角与噪声通道，未实现 DMC 采样通道。
- PPU 采用逐扫描线渲染，对依赖扫描线内精确时序的特殊效果支持有限。
- 不支持即时存档与四屏卡带（四屏按垂直镜像处理）。

## 许可

[MIT](LICENSE)
