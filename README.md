# FamiLite

面向 ESP32-S3 的便携式红白机（NES/Famicom）模拟器固件。工程完全由 C/C++ 重新实现，包含独立的 6502 CPU、PPU、APU、卡带 Mapper、ST7789 显示驱动、I2S 音频输出、SD 卡 ROM 浏览器与按键菜单。

## 功能概览

- 6502 CPU：完整官方指令集与常见非官方指令。
- PPU：256×240 输出，背景与精灵渲染、滚动、8×8/8×16 精灵、精灵 0 命中、VBlank/NMI。
- APU：双脉冲波、三角波、噪声通道，16 kHz 单声道混音。
- 卡带：支持 Mapper 0 / 1 / 2 / 3 / 7。
- 存储：SD 卡读取 `.nes`，电池存档写同名 `.sav`。
- 显示：ST7789 横向 280×240，SPI 80 MHz。
- 音频：MAX98357A 等 I2S 功放，16 kHz、16 位输出。

## 硬件接线

引脚定义集中在 `include/board_profile.h`，完整说明见 `hardware/wiring.md`。

| 模块 | 引脚 |
| --- | --- |
| ST7789 | SCK 12 / MOSI 11 / CS 10 / DC 15 / RST 9 |
| Micro SD | SCK 42 / MOSI 2 / MISO 1 / CS 41 |
| I2S 功放 | BCLK 5 / LRC 6 / DIN 4 |
| 按键 | UP 13 / DOWN 14 / LEFT 8 / RIGHT 17 / A 45 / B 21 / START 47 / SELECT 39 |

## 构建与烧录

```bash
pio run -t upload
pio device monitor -b 115200
```

## 操作说明

- 菜单：UP / DOWN 选择，A 进入，B 翻页，SELECT 打开音量设置。
- 游戏：方向键 + A / B + START / SELECT；同时按住 SELECT + START 约 0.7 秒退出。

## 已知限制

- 未实现 Mapper 4（MMC3）与 DMC 采样通道。
- PPU 采用逐扫描线渲染，对扫描线内精确时序的特殊效果支持有限。
