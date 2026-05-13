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

  uint8_t readMem(uint16_t address);
  void writeMem(uint16_t address, uint8_t value);
  uint8_t readPalette(uint16_t address) const;
  void writePalette(uint16_t address, uint8_t value);
  uint16_t mapNametable(uint16_t address) const;
  void updateNmi();
  void reloadVertical();
  void incrementY();
  void renderLine(int y);
  void fillLine(int y, uint16_t color);
  void tickDot();

  Cart* cart_ = nullptr;
  uint16_t* fb_ = nullptr;

  uint8_t ctrl_ = 0;
  uint8_t mask_ = 0;
  uint8_t ioLatch_ = 0;
  uint8_t oamAddr_ = 0;
  uint8_t readBuf_ = 0;

  bool vblank_ = false;
  bool sprite0_ = false;
  bool overflow_ = false;
  bool nmiLine_ = false;
  bool writeLatch_ = false;
  bool scrollDirty_ = false;

  uint16_t v_ = 0;
  uint16_t t_ = 0;
  uint8_t fineX_ = 0;

  uint8_t scrollFineY_ = 0;
  uint8_t scrollCoarseY_ = 0;
  uint8_t scrollNtY_ = 0;

  int scanline_ = 0;
  int dot_ = 0;
  uint32_t frameCount_ = 0;

  uint8_t vram_[2048];
  uint8_t oam_[256];
  uint8_t palette_[32];

  uint8_t bgPix_[256];
  uint8_t bgPal_[256];
  Sprite sprites_[8];
  int spriteCount_ = 0;
};

}  // namespace fam
