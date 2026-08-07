#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace fam {

enum class Mirroring : uint8_t {
  Horizontal,
  Vertical,
  Single0,
  Single1
};

// iNES 卡带与常见 Mapper 实现（0/1/2/3/7）。
class Cart {
 public:
  Cart();
  ~Cart();

  bool mount(uint8_t* data, size_t size, std::string* error);
  void unmount();
  void reset();

  uint8_t readPrg(uint16_t address);
  void writePrg(uint16_t address, uint8_t value);
  uint8_t readChr(uint16_t address);
  void writeChr(uint16_t address, uint8_t value);

  bool hasBattery() const { return battery_; }
  uint8_t* saveRam() { return prgRam_; }
  size_t saveRamSize() const { return sizeof(prgRam_); }

  Mirroring mirroring() const { return mirror_; }
  uint8_t mapperId() const { return mapperId_; }
  size_t prgSize() const { return prgSize_; }
  size_t chrSize() const { return chrSize_; }
  bool chrIsRam() const { return chrRam_; }

 private:
  uint8_t prgByte(size_t offset) const;
  uint8_t readChrMapped(uint16_t address);
  void resetMapper();
  void updateMmc1Mirror();

  uint8_t* data_ = nullptr;
  size_t dataSize_ = 0;

  const uint8_t* prg_ = nullptr;
  size_t prgSize_ = 0;

  const uint8_t* chrRom_ = nullptr;
  uint8_t* chrRamData_ = nullptr;
  size_t chrSize_ = 0;
  bool chrRam_ = false;

  bool battery_ = false;
  uint8_t mapperId_ = 0;
  Mirroring headerMirror_ = Mirroring::Vertical;
  Mirroring mirror_ = Mirroring::Vertical;

  uint8_t prgRam_[8192];

  // Mapper 1（MMC1）
  uint8_t mmcShift_ = 0;
  uint8_t mmcCount_ = 0;
  uint8_t mmcCtrl_ = 0x0C;
  uint8_t mmcChr0_ = 0;
  uint8_t mmcChr1_ = 0;
  uint8_t mmcPrg_ = 0;

  // Mapper 2（UxROM）
  uint8_t uxPrg_ = 0;

  // Mapper 3（CNROM）
  uint8_t cnChr_ = 0;

  // Mapper 7（AxROM）
  uint8_t axPrg_ = 0;
  bool axMirror_ = false;
};

}  // namespace fam
