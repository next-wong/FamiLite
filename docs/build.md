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
