#include "ppu.h"

#include <cstring>

#include "../../common/memory.h"
#include "../palette/palette.h"

namespace fam {

namespace {

constexpr int kScreenW = 256;
constexpr int kScreenH = 240;

inline uint8_t reverseByte(uint8_t b) {
  b = static_cast<uint8_t>(((b & 0xF0) >> 4) | ((b & 0x0F) << 4));
  b = static_cast<uint8_t>(((b & 0xCC) >> 2) | ((b & 0x33) << 2));
  b = static_cast<uint8_t>(((b & 0xAA) >> 1) | ((b & 0x55) << 1));
  return b;
}
