#include "menu.h"

#include <Arduino.h>
#include <cstdio>
#include <cstring>

#include "../../include/board_profile.h"
#include "../common/keys.h"
#include "../hal/lcd.h"
#include "../hal/pad.h"
#include "canvas.h"
#include "font.h"

namespace fam {

namespace {

constexpr uint16_t kColBg = 0x0000;
constexpr uint16_t kColHeader = 0x001F;
constexpr uint16_t kColText = 0xFFFF;
constexpr uint16_t kColMuted = 0x8410;
constexpr uint16_t kColAccent = 0xFD20;
constexpr uint16_t kColSelectFg = 0x0000;
constexpr uint16_t kColBarBack = 0x4208;

constexpr int kVisibleRows = 7;
constexpr int kRowHeight = 26;
constexpr int kListTop = 34;

}  // namespace

Menu::Menu(Canvas& canvas, Lcd& lcd, Pad& pad, uint8_t& volume)
    : canvas_(canvas), lcd_(lcd), pad_(pad), volume_(volume) {}

int Menu::centeredX(const char* text, uint8_t scale) {
  if (text == nullptr) {
    return 0;
  }
  const int len = static_cast<int>(std::strlen(text));
  const int width = len * (kGlyphWidth + 1) * scale;
  int x = (board::kPanelWidth - width) / 2;
  return x < 0 ? 0 : x;
}

std::string Menu::displayName(const std::string& path) {
  const size_t slash = path.find_last_of('/');
  std::string name =
      (slash == std::string::npos) ? path : path.substr(slash + 1);
  const size_t dot = name.find_last_of('.');
  if (dot != std::string::npos && dot > 0) {
    name = name.substr(0, dot);
  }
  if (name.size() > 30) {
    name.resize(30);
  }
  return name;
}
