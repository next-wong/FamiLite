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
