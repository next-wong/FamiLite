#include "system.h"

#include <cstring>

#include "../../common/keys.h"

namespace fam {

System::System() : cpu_(this) {
  ppu_.attachCart(&cart_);
  std::memset(ram_, 0, sizeof(ram_));
}

System::~System() {
  cart_.unmount();
}

bool System::loadRom(uint8_t* data, size_t size, std::string* error) {
  if (!cart_.mount(data, size, error)) {
    return false;
  }
  if (!ppu_.init()) {
    cart_.unmount();
    if (error) {
      *error = "not enough memory for video buffer";
    }
    return false;
  }
  reset();
  return true;
}

void System::unload() {
  cart_.unmount();
}

void System::reset() {
  std::memset(ram_, 0, sizeof(ram_));
  padKeys_ = 0;
  strobe_ = false;
  shiftReg1_ = 0;
  shiftReg2_ = 0;
  nmiPending_ = false;
  nmiPrev_ = false;

  cart_.reset();
  ppu_.reset();
  apu_.reset();
  cpu_.reset();
  updateNmiEdge();
}

uint8_t System::toSerial(uint8_t keys) {
  uint8_t serial = 0;
  if (keys & kKeyA) {
    serial |= 0x01;
  }
  if (keys & kKeyB) {
    serial |= 0x02;
  }
  if (keys & kKeySelect) {
    serial |= 0x04;
  }
  if (keys & kKeyStart) {
    serial |= 0x08;
  }
  if (keys & kKeyUp) {
    serial |= 0x10;
  }
  if (keys & kKeyDown) {
    serial |= 0x20;
  }
  if (keys & kKeyLeft) {
    serial |= 0x40;
  }
  if (keys & kKeyRight) {
    serial |= 0x80;
  }
  return serial;
}

void System::handleOamDma(uint8_t page) {
  const uint16_t base = static_cast<uint16_t>(page) << 8;
  for (int i = 0; i < 256; ++i) {
    const uint8_t value = read(static_cast<uint16_t>(base + i));
    ppu_.writeOamDma(value);
  }
  advance(513);
}

void System::updateNmiEdge() {
  const bool line = ppu_.nmiLine();
  if (line && !nmiPrev_) {
    nmiPending_ = true;
  }
  nmiPrev_ = line;
}
