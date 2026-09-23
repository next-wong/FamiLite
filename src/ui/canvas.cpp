#include "canvas.h"

#include <cstring>

#include "../../include/board_profile.h"
#include "../common/memory.h"
#include "../hal/lcd.h"
#include "font.h"

namespace fam {

Canvas::Canvas() = default;

Canvas::~Canvas() {
  releaseBig(pixels_);
  pixels_ = nullptr;
}

bool Canvas::begin() {
  if (pixels_ == nullptr) {
    pixels_ = reinterpret_cast<uint16_t*>(
        allocBig(static_cast<size_t>(board::kPanelWidth) *
                 board::kPanelHeight * sizeof(uint16_t)));
  }
  if (pixels_ == nullptr) {
    return false;
  }
  clear(0x0000);
  return true;
}

int Canvas::width() const {
  return board::kPanelWidth;
}

int Canvas::height() const {
  return board::kPanelHeight;
}

void Canvas::clear(uint16_t color) {
  if (pixels_ == nullptr) {
    return;
  }
  const size_t total =
      static_cast<size_t>(board::kPanelWidth) * board::kPanelHeight;
  for (size_t i = 0; i < total; ++i) {
    pixels_[i] = color;
  }
}

void Canvas::fillRect(int x, int y, int w, int h, uint16_t color) {
  if (pixels_ == nullptr || w <= 0 || h <= 0) {
    return;
  }
  int x0 = x;
  int y0 = y;
  int x1 = x + w;
  int y1 = y + h;
  if (x0 < 0) {
    x0 = 0;
  }
  if (y0 < 0) {
    y0 = 0;
  }
  if (x1 > board::kPanelWidth) {
    x1 = board::kPanelWidth;
  }
  if (y1 > board::kPanelHeight) {
    y1 = board::kPanelHeight;
  }
  if (x0 >= x1 || y0 >= y1) {
    return;
  }
