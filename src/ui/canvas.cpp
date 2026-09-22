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
