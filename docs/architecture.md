# 架构说明

FamiLite 按「模拟器核心 / 硬件抽象 / 界面」三层拆分，核心层不依赖 Arduino，只通过 `CpuBus` 与外部交互，便于在 PC 上单独推演与测试。

## 分层

| 层 | 目录 | 职责 |
| --- | --- | --- |
| 入口与调度 | `src/app` | 启动流程、SD 卡重试、ROM 列表、游戏主循环、音量持久化 |
| 模拟器核心 | `src/emu` | 6502 CPU、2C02 PPU、2A03 APU、iNES 卡带与 Mapper、整机总线 |
| 硬件抽象 | `src/hal` | ST7789 面板、按键扫描、I2S 音频输出、SD 卡与存档 |
| 界面 | `src/ui` | 3×5 点阵字库、RGB565 画布、列表/音量/启动/错误界面 |
| 公共 | `src/common` | 按键位定义、PSRAM 优先的大块内存分配 |
| 板级配置 | `include` | 引脚、分辨率、音频参数，全部为编译期常量 |

## 核心数据流

```text
Shell::playGame
  └─ RomStore::loadRom ──► System::loadRom ──► Cart::mount（解析 iNES、选择 Mapper）
                                │
                                ├─ PPU 读卡带 CHR / nametable
                                ├─ CPU 读写总线（RAM、PPU 寄存器、APU 寄存器、PRG ROM）
                                └─ APU 写 16kHz 采样到 sampleBuf_

每帧：
  System::runFrame()
    ├─ apu_.clearSamples()
    ├─ while (PPU 未产生新帧) cpu_.step()
    │     └─ CPU 周期通过 CpuBus::advance 同时驱动 PPU 与 APU
    └─ 返回 PPU 帧缓冲（256×240 RGB565）与 APU 采样
```

`Shell` 主循环用 `esp_timer_get_time()` 把节奏固定在约 60 FPS，每帧把帧缓冲推给 `Lcd`、把采样写入 `AudioOut` 的环形缓冲，由独立任务负责 I2S 发送。
