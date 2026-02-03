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

  bool begin();
  bool mounted() const { return mounted_; }
  std::vector<std::string> listRoms() const;
  uint8_t* loadRom(const std::string& path, size_t& outSize,
                   std::string* error) const;
  bool loadBattery(const std::string& romPath, uint8_t* dst, size_t size) const;
  bool saveBattery(const std::string& romPath, const uint8_t* src,
                   size_t size) const;

 private:
  static std::string savePathFor(const std::string& romPath);

  SPIClass sdPort_;
  bool mounted_ = false;
};

}  // namespace fam
