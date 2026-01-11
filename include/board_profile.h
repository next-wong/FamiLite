#pragma once

// 硬件引脚与屏幕参数集中定义，修改接线时只需调整这里。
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
constexpr int kKeyUp = 13;
constexpr int kKeyDown = 14;
constexpr int kKeyLeft = 8;
constexpr int kKeyRight = 17;
constexpr int kKeyA = 45;
constexpr int kKeyB = 21;
constexpr int kKeyStart = 47;
constexpr int kKeySelect = 39;

}  // namespace board
