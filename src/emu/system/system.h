#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "../apu/apu.h"
#include "../cart/cart.h"
#include "../cpu/cpu.h"
#include "../ppu/ppu.h"

namespace fam {

// 整机总线：连接 CPU、PPU、APU、卡带、手柄与 2KB 内存。
class System : public CpuBus {
 public:
  System();
  ~System();

  bool loadRom(uint8_t* data, size_t size, std::string* error);
  void unload();
  void reset();

  void setPad(uint8_t keys) { padKeys_ = keys; }
  void setAudioRate(uint32_t rate) { apu_.setSampleRate(rate); }
  void runFrame();

  const uint16_t* video() const { return ppu_.framebuffer(); }
  const int16_t* audio() const { return apu_.samples(); }
  uint16_t audioCount() const { return apu_.sampleCount(); }
  Cart& cart() { return cart_; }
