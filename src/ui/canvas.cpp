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
