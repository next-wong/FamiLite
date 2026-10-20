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

void Menu::drawSplash() {
  canvas_.clear(kColBg);

  // 用矩形拼出一个卡带轮廓
  canvas_.fillRect(114, 38, 52, 16, 0x4208);
  for (int i = 0; i < 6; ++i) {
    canvas_.fillRect(118 + i * 8, 34, 4, 6, 0xC618);
  }
  canvas_.fillRect(104, 54, 72, 96, 0x8C71);
  canvas_.fillRect(104, 142, 72, 8, 0x4208);
  canvas_.fillRect(112, 68, 56, 48, kColAccent);
  canvas_.fillRect(120, 80, 40, 5, 0x0000);
  canvas_.fillRect(120, 92, 28, 5, 0x0000);
  canvas_.fillRect(120, 104, 36, 3, 0x0000);

  canvas_.drawText(centeredX("FAMILITE", 3), 172, "FAMILITE", kColText,
                   kColBg, 3);
  canvas_.drawText(centeredX("ESP32-S3 NES", 2), 204, "ESP32-S3 NES",
                   kColMuted, kColBg, 2);
  canvas_.present(lcd_);
}

void Menu::drawLoading(const std::string& romPath) {
  canvas_.clear(kColBg);
  canvas_.drawText(centeredX("LOADING", 3), 84, "LOADING", kColText, kColBg, 3);
  const std::string name = displayName(romPath);
  canvas_.drawText(centeredX(name.c_str(), 2), 128, name.c_str(), kColAccent,
                   kColBg, 2);
  canvas_.drawText(centeredX("PLEASE WAIT", 2), 162, "PLEASE WAIT", kColMuted,
                   kColBg, 2);
  canvas_.present(lcd_);
}

void Menu::drawError(const std::string& title, const std::string& detail) {
  canvas_.clear(kColBg);
  canvas_.fillRect(0, 0, board::kPanelWidth, 28, kColHeader);

  const uint8_t titleScale = title.size() <= 10 ? 3 : 2;
  const int titleY = titleScale == 3 ? 5 : 8;
  canvas_.drawText(centeredX(title.c_str(), titleScale), titleY, title.c_str(),
                   kColText, kColHeader, titleScale);

  for (size_t pos = 0, line = 0; pos < detail.size() && line < 3;
       pos += 32, ++line) {
    const std::string part = detail.substr(pos, 32);
    canvas_.drawText(centeredX(part.c_str(), 2), 112 + static_cast<int>(line) * 18,
                     part.c_str(), kColText, kColBg, 2);
  }

  canvas_.drawText(centeredX("PRESS A TO CONTINUE", 2), 214,
                   "PRESS A TO CONTINUE", kColMuted, kColBg, 2);
  canvas_.present(lcd_);

  const uint32_t start = millis();
  uint8_t last = pad_.scan();
  for (;;) {
    const uint8_t keys = pad_.scan();
    if ((keys & kKeyA) && !(last & kKeyA)) {
      break;
    }
    last = keys;
    if (millis() - start > 4000) {
      break;
    }
    delay(10);
  }
}

void Menu::drawNoRoms() {
  canvas_.clear(kColBg);
  canvas_.fillRect(0, 0, board::kPanelWidth, 28, kColHeader);
  canvas_.drawText(centeredX("ROM LIST", 3), 5, "ROM LIST", kColText, kColHeader,
                   3);
  canvas_.drawText(centeredX("NO GAMES FOUND", 3), 78, "NO GAMES FOUND",
                   kColAccent, kColBg, 3);
  canvas_.drawText(centeredX("COPY .NES FILES TO SD", 2), 122,
                   "COPY .NES FILES TO SD", kColText, kColBg, 2);
  canvas_.drawText(centeredX("ROOT OR /ROMS FOLDER", 2), 142,
                   "ROOT OR /ROMS FOLDER", kColText, kColBg, 2);
  canvas_.drawText(centeredX("PRESS A TO RESCAN", 2), 202, "PRESS A TO RESCAN",
                   kColMuted, kColBg, 2);
  canvas_.present(lcd_);
}

void Menu::drawList(const std::vector<std::string>& roms, int selected,
                    int top) {
  canvas_.clear(kColBg);
  canvas_.fillRect(0, 0, board::kPanelWidth, 28, kColHeader);
  canvas_.drawText(centeredX("ROM LIST", 3), 5, "ROM LIST", kColText, kColHeader,
                   3);

  const int count = static_cast<int>(roms.size());
  for (int row = 0; row < kVisibleRows; ++row) {
    const int index = top + row;
    if (index >= count) {
      break;
    }
    const int y = kListTop + row * kRowHeight;
    const bool isSelected = (index == selected);
    const uint16_t rowBg = isSelected ? kColAccent : kColBg;
    const uint16_t rowFg = isSelected ? kColSelectFg : kColText;
    if (isSelected) {
      canvas_.fillRect(4, y, 272, 22, kColAccent);
    }
    const std::string name = displayName(roms[index]);
    canvas_.drawText(12, y + 5, name.c_str(), rowFg, rowBg, 2);
  }

  if (top > 0) {
    canvas_.drawText(266, 34, "^", kColMuted, kColBg, 2);
  }
  if (top + kVisibleRows < count) {
    canvas_.drawText(266, 192, "V", kColMuted, kColBg, 2);
  }

  canvas_.drawText(12, 214, "UP/DN MOVE  A PLAY", kColMuted, kColBg, 2);
  canvas_.drawText(12, 228, "SEL VOLUME  B PAGE", kColMuted, kColBg, 2);
  canvas_.present(lcd_);
}

void Menu::drawVolume() {
  canvas_.clear(kColBg);
  canvas_.fillRect(0, 0, board::kPanelWidth, 28, kColHeader);
  canvas_.drawText(centeredX("VOLUME", 3), 5, "VOLUME", kColText, kColHeader, 3);

  char text[16];
  std::snprintf(text, sizeof(text), "VOL %u%%",
                static_cast<unsigned>(volume_));
  canvas_.drawText(centeredX(text, 3), 86, text, kColAccent, kColBg, 3);

  canvas_.fillRect(24, 136, 232, 22, kColBarBack);
  const int barWidth = static_cast<int>(volume_) * 232 / 100;
  if (barWidth > 0) {
    canvas_.fillRect(24, 136, barWidth, 22, kColAccent);
  }

  canvas_.drawText(centeredX("UP/DN ADJUST", 2), 190, "UP/DN ADJUST", kColText,
                   kColBg, 2);
  canvas_.drawText(centeredX("A/B BACK", 2), 212, "A/B BACK", kColMuted, kColBg,
                   2);
  canvas_.present(lcd_);
}

void Menu::runVolume() {
  drawVolume();
  uint8_t last = pad_.scan();
  uint8_t held = 0;
  uint32_t start = 0;
  uint32_t lastRepeat = 0;

  for (;;) {
    const uint8_t keys = pad_.scan();
    const uint8_t edge = static_cast<uint8_t>(keys & ~last);
    last = keys;
    const uint32_t now = millis();

    if (edge & (kKeyA | kKeyB)) {
      return;
    }

    bool changed = false;
    int delta = 0;
    if (keys & kKeyUp) {
      if (edge & kKeyUp) {
        held = kKeyUp;
        start = now;
        lastRepeat = now;
        delta = 5;
      } else if (held == kKeyUp && now - start > 400 &&
                 now - lastRepeat > 100) {
        lastRepeat = now;
        delta = 5;
      }
    } else if (keys & kKeyDown) {
      if (edge & kKeyDown) {
        held = kKeyDown;
        start = now;
        lastRepeat = now;
        delta = -5;
      } else if (held == kKeyDown && now - start > 400 &&
                 now - lastRepeat > 100) {
        lastRepeat = now;
        delta = -5;
      }
    } else {
      held = 0;
    }

    if (delta > 0) {
      if (volume_ < 100) {
        volume_ = static_cast<uint8_t>(volume_ + delta > 100 ? 100
                                                             : volume_ + delta);
        changed = true;
        volumeChanged_ = true;
      }
    } else if (delta < 0) {
      if (volume_ > 0) {
        const int next = static_cast<int>(volume_) + delta;
        volume_ = static_cast<uint8_t>(next < 0 ? 0 : next);
        changed = true;
        volumeChanged_ = true;
      }
    }

    if (changed) {
      drawVolume();
    }
    delay(8);
  }
}

int Menu::run(const std::vector<std::string>& roms) {
  volumeChanged_ = false;
  if (roms.empty()) {
    drawNoRoms();
    uint8_t last = pad_.scan();
    for (;;) {
      const uint8_t keys = pad_.scan();
      if ((keys & kKeyA) && !(last & kKeyA)) {
        break;
      }
      last = keys;
      delay(10);
    }
    return -1;
  }

  int selected = 0;
  int top = 0;
  drawList(roms, selected, top);

  uint8_t lastKeys = pad_.scan();
  navKey_ = 0;
  for (;;) {
    const uint8_t keys = pad_.scan();
    const uint8_t edge = static_cast<uint8_t>(keys & ~lastKeys);
    lastKeys = keys;
    const uint32_t now = millis();

    bool up = false;
    bool down = false;
    if (keys & kKeyUp) {
      if (edge & kKeyUp) {
        up = true;
        navKey_ = kKeyUp;
        navStart_ = now;
        navLast_ = now;
      } else if (navKey_ == kKeyUp && now - navStart_ > 380 &&
                 now - navLast_ > 110) {
        up = true;
        navLast_ = now;
      }
    } else if (keys & kKeyDown) {
      if (edge & kKeyDown) {
        down = true;
        navKey_ = kKeyDown;
        navStart_ = now;
        navLast_ = now;
      } else if (navKey_ == kKeyDown && now - navStart_ > 380 &&
                 now - navLast_ > 110) {
        down = true;
        navLast_ = now;
      }
    } else {
      navKey_ = 0;
    }

    bool dirty = false;
    if (up && selected > 0) {
      --selected;
      dirty = true;
    }
    if (down && selected + 1 < static_cast<int>(roms.size())) {
      ++selected;
      dirty = true;
    }
    if (edge & kKeyB) {
      if (selected + kVisibleRows < static_cast<int>(roms.size())) {
        selected += kVisibleRows;
      } else {
        selected = 0;
      }
      dirty = true;
    }
    if (edge & kKeySelect) {
      runVolume();
      lastKeys = pad_.scan();
      dirty = true;
    }
    if (edge & kKeyA) {
      return selected;
    }

    if (selected < top) {
      top = selected;
    }
    if (selected >= top + kVisibleRows) {
      top = selected - kVisibleRows + 1;
    }
    if (dirty) {
      drawList(roms, selected, top);
    }
    delay(8);
  }
}

}  // namespace fam
