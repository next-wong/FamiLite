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

  // CpuBus 接口
  uint8_t read(uint16_t address) override;
  void write(uint16_t address, uint8_t value) override;
  void advance(uint32_t cpuCycles) override;
  bool irqActive() const override { return apu_.irqActive(); }
  bool takeNmi() override;

 private:
  static uint8_t toSerial(uint8_t keys);
  void handleOamDma(uint8_t page);
  void updateNmiEdge();

  Cart cart_;
  Ppu ppu_;
  Apu apu_;
  Cpu cpu_;

  uint8_t ram_[2048];
  uint8_t padKeys_ = 0;
  bool strobe_ = false;
  uint8_t shiftReg1_ = 0;
  uint8_t shiftReg2_ = 0;
  bool nmiPending_ = false;
  bool nmiPrev_ = false;
};

}  // namespace fam
