#include "ppu.h"

#include <cstring>

#include "../../common/memory.h"
#include "../palette/palette.h"

namespace fam {

namespace {

constexpr int kScreenW = 256;
constexpr int kScreenH = 240;

inline uint8_t reverseByte(uint8_t b) {
  b = static_cast<uint8_t>(((b & 0xF0) >> 4) | ((b & 0x0F) << 4));
  b = static_cast<uint8_t>(((b & 0xCC) >> 2) | ((b & 0x33) << 2));
  b = static_cast<uint8_t>(((b & 0xAA) >> 1) | ((b & 0x55) << 1));
  return b;
}

inline uint8_t paletteSlot(uint16_t address) {
  uint8_t idx = static_cast<uint8_t>(address & 0x1F);
  if ((idx & 0x13) == 0x10) {
    idx = static_cast<uint8_t>(idx & ~0x10);
  }
  return idx;
}

}  // namespace

Ppu::Ppu() {
  std::memset(vram_, 0, sizeof(vram_));
  std::memset(oam_, 0, sizeof(oam_));
  std::memset(palette_, 0, sizeof(palette_));
  std::memset(bgPix_, 0, sizeof(bgPix_));
  std::memset(bgPal_, 0, sizeof(bgPal_));
}

Ppu::~Ppu() {
  releaseBig(fb_);
  fb_ = nullptr;
}

bool Ppu::init() {
  if (fb_ == nullptr) {
    fb_ = reinterpret_cast<uint16_t*>(allocBig(
        static_cast<size_t>(kScreenW) * kScreenH * sizeof(uint16_t)));
  }
  if (fb_ == nullptr) {
    return false;
  }
  std::memset(fb_, 0, static_cast<size_t>(kScreenW) * kScreenH * sizeof(uint16_t));
  return true;
}

void Ppu::reset() {
  ctrl_ = 0;
  mask_ = 0;
  ioLatch_ = 0;
  oamAddr_ = 0;
  readBuf_ = 0;
  vblank_ = false;
  sprite0_ = false;
  overflow_ = false;
  nmiLine_ = false;
  writeLatch_ = false;
  scrollDirty_ = false;
  v_ = 0;
  t_ = 0;
  fineX_ = 0;
  scrollFineY_ = 0;
  scrollCoarseY_ = 0;
  scrollNtY_ = 0;
  scanline_ = 0;
  dot_ = 0;
  frameCount_ = 0;
  spriteCount_ = 0;

  std::memset(vram_, 0, sizeof(vram_));
  std::memset(oam_, 0, sizeof(oam_));
  std::memset(palette_, 0x0F, sizeof(palette_));
  std::memset(bgPix_, 0, sizeof(bgPix_));
  std::memset(bgPal_, 0, sizeof(bgPal_));
  if (fb_ != nullptr) {
    std::memset(fb_, 0, static_cast<size_t>(kScreenW) * kScreenH * sizeof(uint16_t));
  }
}

void Ppu::updateNmi() {
  nmiLine_ = vblank_ && ((ctrl_ & 0x80) != 0);
}

uint16_t Ppu::mapNametable(uint16_t address) const {
  const uint16_t a = static_cast<uint16_t>(address & 0x0FFF);
  uint16_t index = 0;
  const Mirroring mode = cart_ ? cart_->mirroring() : Mirroring::Vertical;
  switch (mode) {
    case Mirroring::Horizontal:
      index = static_cast<uint16_t>((a >> 11) & 1);
      break;
    case Mirroring::Vertical:
      index = static_cast<uint16_t>((a >> 10) & 1);
      break;
    case Mirroring::Single0:
      index = 0;
      break;
    case Mirroring::Single1:
      index = 1;
      break;
  }
  return static_cast<uint16_t>((index << 10) | (a & 0x03FF));
}

uint8_t Ppu::readPalette(uint16_t address) const {
  const uint8_t slot = paletteSlot(address);
  uint8_t value = static_cast<uint8_t>(palette_[slot] & 0x3F);
  if (mask_ & 0x01) {
    value = static_cast<uint8_t>(value & 0x30);
  }
  return value;
}

void Ppu::writePalette(uint16_t address, uint8_t value) {
  palette_[paletteSlot(address)] = static_cast<uint8_t>(value & 0x3F);
}

uint8_t Ppu::readMem(uint16_t address) {
  address = static_cast<uint16_t>(address & 0x3FFF);
  if (address < 0x2000) {
    return cart_ ? cart_->readChr(address) : 0;
  }
  if (address < 0x3F00) {
    return vram_[mapNametable(address)];
  }
  return readPalette(address);
}

void Ppu::writeMem(uint16_t address, uint8_t value) {
  address = static_cast<uint16_t>(address & 0x3FFF);
  if (address < 0x2000) {
    if (cart_) {
      cart_->writeChr(address, value);
    }
    return;
  }
  if (address < 0x3F00) {
    vram_[mapNametable(address)] = value;
    return;
  }
  writePalette(address, value);
}

uint8_t Ppu::readRegister(uint16_t reg) {
  switch (reg & 0x07) {
    case 2: {
      uint8_t value = static_cast<uint8_t>(ioLatch_ & 0x1F);
      if (vblank_) {
        value |= 0x80;
      }
      if (sprite0_) {
        value |= 0x40;
      }
      if (overflow_) {
        value |= 0x20;
      }
      vblank_ = false;
      writeLatch_ = false;
      updateNmi();
      return value;
    }
    case 4:
      return oam_[oamAddr_];
    case 7: {
      uint8_t value = 0;
      const uint16_t address = static_cast<uint16_t>(v_ & 0x3FFF);
      if (address >= 0x3F00) {
        value = readPalette(address);
        readBuf_ = readMem(static_cast<uint16_t>(v_ - 0x1000));
      } else {
        value = readBuf_;
        readBuf_ = readMem(v_);
      }
      const uint16_t step = (ctrl_ & 0x04) ? 32 : 1;
      v_ = static_cast<uint16_t>((v_ + step) & 0x7FFF);
      return value;
    }
    default:
      return ioLatch_;
  }
}

void Ppu::writeRegister(uint16_t reg, uint8_t value) {
  ioLatch_ = value;
  switch (reg & 0x07) {
    case 0:
      ctrl_ = value;
      t_ = static_cast<uint16_t>((t_ & 0xF3FF) | ((value & 0x03) << 10));
      updateNmi();
      break;
    case 1:
      mask_ = value;
      break;
    case 3:
      oamAddr_ = value;
      break;
    case 4:
      oam_[oamAddr_++] = value;
      break;
    case 5:
      if (!writeLatch_) {
        t_ = static_cast<uint16_t>((t_ & 0x7FE0) | (value >> 3));
        fineX_ = static_cast<uint8_t>(value & 0x07);
        writeLatch_ = true;
      } else {
        t_ = static_cast<uint16_t>((t_ & 0x0C1F) |
                                   ((value & 0x07) << 12) |
                                   ((value & 0xF8) << 2));
        writeLatch_ = false;
        scrollDirty_ = true;
      }
      break;
    case 6:
      if (!writeLatch_) {
        t_ = static_cast<uint16_t>((t_ & 0x00FF) | ((value & 0x3F) << 8));
        writeLatch_ = true;
      } else {
        t_ = static_cast<uint16_t>((t_ & 0xFF00) | value);
        v_ = t_;
        writeLatch_ = false;
        scrollDirty_ = true;
      }
      break;
    case 7: {
      writeMem(v_, value);
      const uint16_t step = (ctrl_ & 0x04) ? 32 : 1;
      v_ = static_cast<uint16_t>((v_ + step) & 0x7FFF);
      break;
    }
    default:
      break;
  }
}

void Ppu::writeOamDma(uint8_t value) {
  oam_[oamAddr_++] = value;
}

void Ppu::reloadVertical() {
  scrollFineY_ = static_cast<uint8_t>((t_ >> 12) & 0x07);
  scrollCoarseY_ = static_cast<uint8_t>((t_ >> 5) & 0x1F);
  scrollNtY_ = static_cast<uint8_t>((t_ >> 11) & 0x01);
}

void Ppu::incrementY() {
  if (scrollFineY_ < 7) {
    ++scrollFineY_;
    return;
  }
  scrollFineY_ = 0;
  if (scrollCoarseY_ == 29) {
    scrollCoarseY_ = 0;
    scrollNtY_ ^= 1;
  } else if (scrollCoarseY_ == 31) {
    scrollCoarseY_ = 0;
  } else {
    ++scrollCoarseY_;
  }
}

void Ppu::fillLine(int y, uint16_t color) {
  uint16_t* row = fb_ + static_cast<size_t>(y) * kScreenW;
  for (int x = 0; x < kScreenW; ++x) {
    row[x] = color;
  }
}

void Ppu::renderLine(int y) {
  if (fb_ == nullptr) {
    return;
  }

  const bool showBg = (mask_ & 0x08) != 0;
  const bool showSp = (mask_ & 0x10) != 0;

  if (!showBg && !showSp) {
    uint8_t raw = static_cast<uint8_t>(palette_[0] & 0x3F);
    if (mask_ & 0x01) {
      raw = static_cast<uint8_t>(raw & 0x30);
    }
    fillLine(y, kPalette565[raw]);
    return;
  }

  // 背景：按扫描线取 33 个瓦片覆盖 256 像素
  if (showBg) {
    const uint8_t baseCoarseX = static_cast<uint8_t>(t_ & 0x1F);
    const uint8_t baseNtX = static_cast<uint8_t>((t_ >> 10) & 0x01);
    const uint16_t bgPatternBase = (ctrl_ & 0x10) ? 0x1000 : 0x0000;

    for (int col = 0; col < 33; ++col) {
      const int worldCol = static_cast<int>(baseCoarseX) + col;
      const uint8_t ntX = static_cast<uint8_t>(baseNtX ^ ((worldCol >> 5) & 1));
      const uint8_t cx = static_cast<uint8_t>(worldCol & 0x1F);

      const uint16_t ntAddr = static_cast<uint16_t>(
          0x2000 | (scrollNtY_ << 11) | (ntX << 10) |
          (scrollCoarseY_ << 5) | cx);
      const uint8_t tile = readMem(ntAddr);

      const uint16_t atAddr = static_cast<uint16_t>(
          0x23C0 | (scrollNtY_ << 11) | (ntX << 10) |
          ((scrollCoarseY_ >> 2) << 3) | (cx >> 2));
      const uint8_t attr = readMem(atAddr);
      const uint8_t shift = static_cast<uint8_t>(
          ((scrollCoarseY_ & 2) << 1) | (cx & 2));
      const uint8_t pal = static_cast<uint8_t>((attr >> shift) & 0x03);

      const uint16_t patAddr = static_cast<uint16_t>(
          bgPatternBase | (tile << 4) | scrollFineY_);
      const uint8_t lo = readMem(patAddr);
      const uint8_t hi = readMem(static_cast<uint16_t>(patAddr + 8));

      for (int j = 0; j < 8; ++j) {
        const int x = col * 8 + j - fineX_;
        if (x < 0 || x >= kScreenW) {
          continue;
        }
        const uint8_t bit = static_cast<uint8_t>(7 - j);
        const uint8_t pixel = static_cast<uint8_t>(
            ((lo >> bit) & 1) | (((hi >> bit) & 1) << 1));
        bgPix_[x] = pixel;
        bgPal_[x] = pal;
      }
    }
  } else {
    std::memset(bgPix_, 0, sizeof(bgPix_));
    std::memset(bgPal_, 0, sizeof(bgPal_));
  }

  // 精灵：为当前扫描线挑选最多 8 个精灵
  spriteCount_ = 0;
  if (showSp) {
    const int height = (ctrl_ & 0x20) ? 16 : 8;
    for (int i = 0; i < 64; ++i) {
      const uint8_t oy = oam_[i * 4 + 0];
      const int top = static_cast<int>(oy) + 1;
      if (y < top || y >= top + height) {
        continue;
      }
      if (spriteCount_ >= 8) {
        overflow_ = true;
        break;
      }

      uint8_t row = static_cast<uint8_t>(y - top);
      const uint8_t tile = oam_[i * 4 + 1];
      const uint8_t attr = oam_[i * 4 + 2];
      if (attr & 0x80) {
        row = static_cast<uint8_t>(height - 1 - row);
      }

      uint16_t table = 0;
      uint8_t tileIndex = tile;
      if (height == 16) {
        table = (tile & 0x01) ? 0x1000 : 0x0000;
        tileIndex = static_cast<uint8_t>((tile & 0xFE) + (row >= 8 ? 1 : 0));
        row = static_cast<uint8_t>(row & 0x07);
      } else {
        table = (ctrl_ & 0x08) ? 0x1000 : 0x0000;
      }

      const uint16_t addr = static_cast<uint16_t>(
          table | (static_cast<uint16_t>(tileIndex) << 4) | row);
      uint8_t lo = readMem(addr);
      uint8_t hi = readMem(static_cast<uint16_t>(addr + 8));
      if (attr & 0x40) {
        lo = reverseByte(lo);
        hi = reverseByte(hi);
      }

      Sprite& s = sprites_[spriteCount_++];
      s.x = oam_[i * 4 + 3];
      s.attr = attr;
      s.lo = lo;
      s.hi = hi;
      s.zero = (i == 0);
    }
  }

  uint16_t* row = fb_ + static_cast<size_t>(y) * kScreenW;
  const bool bgLeft = (mask_ & 0x02) != 0;
  const bool spLeft = (mask_ & 0x04) != 0;
  const bool gray = (mask_ & 0x01) != 0;

  for (int x = 0; x < kScreenW; ++x) {
    uint8_t bp = bgPix_[x];
    uint8_t bpal = bgPal_[x];
    if (!showBg || (x < 8 && !bgLeft)) {
      bp = 0;
    }

    int chosen = -1;
    uint8_t spColor = 0;
    if (showSp) {
      for (int i = 0; i < spriteCount_; ++i) {
        const Sprite& s = sprites_[i];
        const int dx = x - static_cast<int>(s.x);
        if (dx < 0 || dx >= 8) {
          continue;
        }
        const uint8_t bit = static_cast<uint8_t>(7 - dx);
        const uint8_t pixel = static_cast<uint8_t>(
            ((s.lo >> bit) & 1) | (((s.hi >> bit) & 1) << 1));
        if (pixel == 0) {
          continue;
        }
        if (x < 8 && !spLeft) {
          break;
        }
        chosen = i;
        spColor = pixel;
        break;
      }
    }

    if (chosen >= 0 && sprites_[chosen].zero && bp != 0 && showBg && showSp &&
        x != 255) {
      sprite0_ = true;
    }

    uint8_t colorIndex = 0;
    if (chosen >= 0 &&
        (!(sprites_[chosen].attr & 0x20) || bp == 0)) {
      colorIndex = static_cast<uint8_t>(
          0x10 | ((sprites_[chosen].attr & 0x03) << 2) | spColor);
    } else if (bp != 0) {
      colorIndex = static_cast<uint8_t>((bpal << 2) | bp);
    }

    uint8_t raw = static_cast<uint8_t>(palette_[colorIndex] & 0x3F);
    if (gray) {
      raw = static_cast<uint8_t>(raw & 0x30);
    }
    row[x] = kPalette565[raw];
  }
}

void Ppu::tickDot() {
  if (scanline_ == 261 && dot_ == 0) {
    reloadVertical();
    scrollDirty_ = false;
  } else if (scanline_ < kScreenH && dot_ == 0) {
    if (scrollDirty_) {
      reloadVertical();
      scrollDirty_ = false;
    }
    renderLine(scanline_);
    incrementY();
  }

  if (scanline_ == 241 && dot_ == 1) {
    if (!vblank_) {
      vblank_ = true;
      updateNmi();
    }
  } else if (scanline_ == 261 && dot_ == 1) {
    vblank_ = false;
    sprite0_ = false;
    overflow_ = false;
    updateNmi();
  }

  ++dot_;
  if (dot_ >= 341) {
    dot_ = 0;
    ++scanline_;
    if (scanline_ >= 262) {
      scanline_ = 0;
      ++frameCount_;
    }
  }
}

void Ppu::step(uint32_t dots) {
  while (dots-- > 0) {
    tickDot();
  }
}

}  // namespace fam
