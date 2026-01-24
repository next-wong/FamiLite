#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <cstddef>
#include <cstdint>

namespace fam {

// ST7789 面板驱动（280x240，横向）。
class Lcd {
 public:
  Lcd();
