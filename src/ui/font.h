#pragma once

#include <cstdint>

namespace fam {

constexpr int kGlyphWidth = 3;
constexpr int kGlyphHeight = 5;

// 返回 5 行、每行 3 位（bit2 为最左像素）的字形数据。
const uint8_t* glyphRows(char c);

}  // namespace fam
