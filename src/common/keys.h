#pragma once

#include <cstdint>

namespace fam {

// 内部按键位定义（与 NES 串行顺序不同，读取时再映射）。
constexpr uint8_t kKeyUp = 1u << 0;
constexpr uint8_t kKeyDown = 1u << 1;
constexpr uint8_t kKeyLeft = 1u << 2;
constexpr uint8_t kKeyRight = 1u << 3;
constexpr uint8_t kKeyA = 1u << 4;
constexpr uint8_t kKeyB = 1u << 5;
constexpr uint8_t kKeySelect = 1u << 6;
constexpr uint8_t kKeyStart = 1u << 7;

}  // namespace fam
