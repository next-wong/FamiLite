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
