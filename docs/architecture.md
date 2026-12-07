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

## 关键模块

### CPU（`src/emu/cpu`）

- 256 项静态指令表，启动时由 `prepareTable()` 一次性展开，解释执行。
- 覆盖全部官方指令与常用非官方指令（LAX/SAX/DCP/ISC/SLO/RLA/SRE/RRA/ANC/ALR/ARR/SBX）。
- 页面跨越时补周期，支持 NMI/IRQ/BRK 与 B 标志压栈。

### PPU（`src/emu/ppu`）

- 逐扫描线渲染：`renderLine(y)` 生成一行背景与精灵像素，写入 256×240 帧缓冲。
- 维护 `v/t` 滚动寄存器、fine X 滚动、背景取数移位、8×8/8×16 精灵与精灵 0 命中。
- VBlank 在 241 行置位并驱动 NMI 边沿；`readRegister`/`writeRegister` 处理 `$2000-$2007`。

### APU（`src/emu/apu`）

- 双脉冲、三角、噪声四个通道，帧序列器按 4/5 步模式驱动包络、长度计数、扫频。
- 以 CPU 时钟累加器降采样到 16 kHz，输出带直流消除的单声道采样。
- 帧 IRQ 通过 `System::irqActive()` 反馈给 CPU。

### 卡带（`src/emu/cart`）

- 解析 16 字节 iNES 头，兼容 NES 2.0 标识位；PRG/CHR 容量、镜像方式、电池存档、Trainer 均按头信息处理。
- Mapper 0（NROM）、1（MMC1，串行移位写）、2（UxROM）、3（CNROM）、7（AxROM）。
- CHR 为 0 时按 8KB CHR-RAM 处理，支持 `writeChr`。

### 总线（`src/emu/system`）

- CPU 地址空间：2KB RAM（镜像到 `$1FFF`）、PPU 寄存器、APU/IO、`$4014` OAM DMA、手柄移位寄存器、`$8000-$FFFF` PRG。
- `$4016/$4017` 写 strobe 后串行移出按键状态，与真实手柄协议一致。

## 内存策略

- `common/memory.h` 的 `allocBig/releaseBig` 优先从 PSRAM 分配，失败时回退内部堆。
- 帧缓冲（256×240×2 ≈ 120KB）、菜单画布与整份 ROM 都走这套分配。
- `System` 对象本身用 `new (std::nothrow)` 放在堆上，避免占用主任务栈。

## 硬件抽象

- `lcd`：SPI2 80MHz，ST7789 横向 280×240，游戏画面在面板内水平居中（偏移 12 像素）。
- `pad`：8 个独立按键，内部上拉，低电平有效，软件消抖并生成 `common/keys.h` 的位掩码。
- `audio_out`：legacy I2S 驱动，16kHz/16bit/立体声，后台任务从环形缓冲取数。
- `rom_store`：SPI3 挂载 SD，扫描根目录与 `/roms` 下的 `.nes`，同名 `.sav` 作为电池存档。

## 已知取舍

- PPU 以扫描线为单位渲染，不追求 dot 级精确时序，依赖逐 dot 效果的少数游戏会有画面偏差。
- 未实现 DMC 通道与 Mapper 4（MMC3）等更复杂的扩展芯片。
- 音频为单声道混音后复制到左右声道。
