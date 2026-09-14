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

bool System::takeNmi() {
  if (!nmiPending_) {
    return false;
  }
  nmiPending_ = false;
  return true;
}

uint8_t System::read(uint16_t address) {
  if (address < 0x2000) {
    return ram_[address & 0x07FF];
  }
  if (address < 0x4000) {
    const uint8_t value =
        ppu_.readRegister(static_cast<uint16_t>(address & 0x07));
    updateNmiEdge();
    return value;
  }
  if (address == 0x4015) {
    return apu_.readStatus();
  }
  if (address == 0x4016) {
    if (strobe_) {
      shiftReg1_ = toSerial(padKeys_);
    }
    const uint8_t bit = static_cast<uint8_t>(shiftReg1_ & 0x01);
    if (!strobe_) {
      shiftReg1_ = static_cast<uint8_t>(shiftReg1_ >> 1);
    }
    return static_cast<uint8_t>(0x40 | bit);
  }
  if (address == 0x4017) {
    if (strobe_) {
      shiftReg2_ = 0;
    }
    const uint8_t bit = static_cast<uint8_t>(shiftReg2_ & 0x01);
    if (!strobe_) {
      shiftReg2_ = static_cast<uint8_t>(shiftReg2_ >> 1);
    }
    return static_cast<uint8_t>(0x40 | bit);
  }
  if (address < 0x4020) {
    return 0;
  }
  if (address < 0x6000) {
    return 0;
  }
  return cart_.readPrg(address);
}

void System::write(uint16_t address, uint8_t value) {
  if (address < 0x2000) {
    ram_[address & 0x07FF] = value;
    return;
  }
  if (address < 0x4000) {
    ppu_.writeRegister(static_cast<uint16_t>(address & 0x07), value);
    updateNmiEdge();
    return;
  }
  if (address == 0x4014) {
    handleOamDma(value);
    return;
  }
  if (address == 0x4016) {
    const bool newStrobe = (value & 0x01) != 0;
    if (newStrobe || strobe_) {
      shiftReg1_ = toSerial(padKeys_);
      shiftReg2_ = 0;
    }
    strobe_ = newStrobe;
    return;
  }
  if (address < 0x4018) {
    apu_.write(address, value);
    return;
  }
  if (address < 0x4020) {
    return;
  }
  if (address < 0x6000) {
    return;
  }
  cart_.writePrg(address, value);
}

void System::advance(uint32_t cpuCycles) {
  apu_.advance(cpuCycles);
  ppu_.step(cpuCycles * 3);
  updateNmiEdge();
}

void System::runFrame() {
  apu_.clearSamples();
  const uint32_t startFrame = ppu_.frameCount();
  while (ppu_.frameCount() == startFrame) {
    cpu_.step();
  }
}

}  // namespace fam
