#pragma once

// 自定义接线的板级配置示例。
// 用法：按实际接线修改下面的常量，然后覆盖 include/board_profile.h。
// 注意：ST7789 面板尺寸与音频采样率改动后，需要确认 lcd.cpp 的初始化序列与
//       audio_out.cpp 的缓冲大小仍然适用。

namespace board {

// 显示面板参数（ST7789，横向 280x240）
constexpr int kPanelWidth = 280;
constexpr int kPanelHeight = 240;
constexpr int kPanelXOffset = 20;   // 面板内部列偏移
constexpr int kGameWidth = 256;
constexpr int kGameHeight = 240;
constexpr int kGameX = (kPanelWidth - kGameWidth) / 2;

// 显示 SPI 总线
constexpr int kLcdSck = 12;
constexpr int kLcdMosi = 11;
constexpr int kLcdCs = 10;
constexpr int kLcdDc = 15;
constexpr int kLcdRst = 9;
constexpr uint32_t kLcdSpiHz = 80000000;

// SD 卡 SPI 总线
constexpr int kSdSck = 42;
constexpr int kSdMosi = 2;
constexpr int kSdMiso = 1;
constexpr int kSdCs = 41;
constexpr uint32_t kSdSpiHz = 20000000;

// I2S 音频功放
constexpr int kAudioBclk = 5;
constexpr int kAudioLrc = 6;
constexpr int kAudioData = 4;
constexpr int kAudioRate = 16000;
constexpr bool kAudioEnabled = true;

// 独立按键（低电平有效，使用内部上拉）
// 示例：把 A / START 从 GPIO 45 / 47 挪到 38 / 40，避免上电时被按键拉低影响启动模式。
constexpr int kKeyUp = 13;
constexpr int kKeyDown = 14;
constexpr int kKeyLeft = 8;
constexpr int kKeyRight = 17;
constexpr int kKeyA = 38;
constexpr int kKeyB = 21;
constexpr int kKeyStart = 40;
constexpr int kKeySelect = 39;

}  // namespace board
