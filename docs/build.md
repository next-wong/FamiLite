# 构建与烧录

## 环境准备

1. 安装 Python 3.9+。
2. 安装 PlatformIO Core：

   ```bash
   pip install -U platformio
   ```

3. 首次构建会自动下载 `espressif32@6.9.0` 平台与 Arduino 框架，耗时较长，请保持网络畅通。

## 常用命令

| 操作 | 命令 |
| --- | --- |
| 编译 | `pio run` |
| 编译并烧录 | `pio run -t upload` |
| 串口监视 | `pio device monitor -b 115200` |
| 清理 | `pio run -t clean` |
| 查看可用串口 | `pio device list` |

也可以使用仓库内的脚本（参数为 PlatformIO 环境名，默认 `esp32-s3-devkitc-1`）：

```powershell
# Windows PowerShell
.\scripts\build.ps1
.\scripts\flash.ps1 -Monitor
```

```bash
# Linux / macOS
./scripts/build.sh
./scripts/build.sh -f -m
```

## 开发板差异

`platformio.ini` 默认按 `esp32-s3-devkitc-1` + `qio_opi`（八线 PSRAM）配置。常见差异：

- **Quad PSRAM 开发板**：把 `board_build.arduino.memory_type` 改为 `qio_qspi`，并把 `board_build.flash_mode` 改为 `qio`。
- **N16R8 模组**：默认配置即可；若串口反复重启，先确认 PSRAM 类型是否匹配。
- **其他引脚接线**：修改 `include/board_profile.h` 后重新编译即可，参考 `examples/custom_board/board_profile.h`。

## 常见问题

### 编译报 `i2s.h` 找不到

工程使用 legacy I2S 驱动，需要 ESP32 Arduino 核心 2.x。PlatformIO 的 `espressif32@6.9.0` 已满足；若自行切换平台版本，请确认未升级到 3.x。

### 烧录失败 / 找不到串口

- 确认数据线支持数据传输，必要时安装 CP210x 或 CH343 驱动。
- 按住 BOOT 再按 RST 进入下载模式后重试。
- 检查 `pio device list` 中的端口号，必要时在命令后加 `-p COMx`。

### 启动后白屏或反复重启

- 多为 PSRAM 配置与模组不匹配，参考上一节调整 `memory_type`。
- 打开串口监视查看异常信息，可将 `platformio.ini` 中的 `-DCORE_DEBUG_LEVEL=0` 改为 `2` 获取更多日志。

### ROM 加载失败

- 确认 ROM 为 iNES 格式（`.nes`），不是 UNIF 或压缩包。
- 用 `python tools/ines_info.py <rom>` 查看 Mapper，目前仅支持 0/1/2/3/7。
