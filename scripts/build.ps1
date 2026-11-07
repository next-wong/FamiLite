# 编译固件。用法：.\scripts\build.ps1 [-Env esp32-s3-devkitc-1] [-Clean]
param(
    [string]$Env = "esp32-s3-devkitc-1",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command pio -ErrorAction SilentlyContinue)) {
    throw "未找到 pio，请先执行: pip install -U platformio"
}

$root = Split-Path -Parent $PSScriptRoot
Push-Location $root
try {
    if ($Clean) {
        pio run -e $Env -t clean
    }
    pio run -e $Env
    if ($LASTEXITCODE -ne 0) {
        throw "编译失败，退出码 $LASTEXITCODE"
    }
    Write-Host "编译完成: .pio\build\$Env\firmware.bin"
}
finally {
    Pop-Location
}
