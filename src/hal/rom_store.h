#pragma once

#include <Arduino.h>
#include <SD.h>
#include <SPI.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace fam {

// SD 卡挂载、ROM 浏览与电池存档读写。
class RomStore {
 public:
  RomStore();
