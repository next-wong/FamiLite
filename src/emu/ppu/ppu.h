#pragma once

#include <cstdint>

#include "../cart/cart.h"

namespace fam {

class Ppu {
 public:
  Ppu();
  ~Ppu();

  bool init();
  void reset();
  void attachCart(Cart* cart) { cart_ = cart; }

  uint8_t readRegister(uint16_t reg);
  void writeRegister(uint16_t reg, uint8_t value);
  void writeOamDma(uint8_t value);

  void step(uint32_t dots);
  bool nmiLine() const { return nmiLine_; }
  uint32_t frameCount() const { return frameCount_; }
  const uint16_t* framebuffer() const { return fb_; }

 private:
  struct Sprite {
    uint8_t x;
    uint8_t attr;
    uint8_t lo;
    uint8_t hi;
    bool zero;
  };
