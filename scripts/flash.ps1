# 编译并烧录，可选烧录后打开串口监视。用法：.\scripts\flash.ps1 [-Env esp32-s3-devkitc-1] [-Port COM5] [-Monitor]
param(
    [string]$Env = "esp32-s3-devkitc-1",
    [string]$Port = "",
    [switch]$Monitor
)

$ErrorActionPreference = "Stop"

if (-not (Get-Command pio -ErrorAction SilentlyContinue)) {
    throw "未找到 pio，请先执行: pip install -U platformio"
}

$root = Split-Path -Parent $PSScriptRoot
$uploadArgs = @("run", "-e", $Env, "-t", "upload")
if ($Port -ne "") {
    $uploadArgs += @("--upload-port", $Port)
}

Push-Location $root
try {
    pio @uploadArgs
    if ($LASTEXITCODE -ne 0) {
        throw "烧录失败，退出码 $LASTEXITCODE（可尝试按住 BOOT 再按 RST 进入下载模式）"
    }
    if ($Monitor) {
        $monitorArgs = @("device", "monitor", "-b", "115200")
        if ($Port -ne "") {
            $monitorArgs += @("-p", $Port)
        }
        pio @monitorArgs
    }
}
finally {
    Pop-Location
}
