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
