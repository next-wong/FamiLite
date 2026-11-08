#!/usr/bin/env bash
# 编译 / 烧录固件。用法：./scripts/build.sh [-e ENV] [-f] [-m]
set -euo pipefail

ENV_NAME="esp32-s3-devkitc-1"
FLASH=0
MONITOR=0

while getopts "e:fmh" opt; do
  case "$opt" in
    e) ENV_NAME="$OPTARG" ;;
    f) FLASH=1 ;;
    m) MONITOR=1 ;;
    h)
      echo "用法: $0 [-e ENV] [-f 烧录] [-m 串口监视]"
      exit 0
      ;;
    *)
      echo "未知参数，使用 -h 查看用法" >&2
      exit 1
      ;;
  esac
done

if ! command -v pio >/dev/null 2>&1; then
  echo "未找到 pio，请先执行: pip install -U platformio" >&2
  exit 1
fi

cd "$(dirname "$0")/.."

if [ "$FLASH" -eq 1 ]; then
  pio run -e "$ENV_NAME" -t upload
else
  pio run -e "$ENV_NAME"
fi

if [ "$MONITOR" -eq 1 ]; then
  pio device monitor -b 115200
fi
