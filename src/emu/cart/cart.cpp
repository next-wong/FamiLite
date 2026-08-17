#include "cart.h"

#include <cstdio>
#include <cstring>

#include "../../common/memory.h"

namespace fam {

Cart::Cart() {
  std::memset(prgRam_, 0, sizeof(prgRam_));
}

Cart::~Cart() {
  unmount();
}

void Cart::unmount() {
  releaseBig(chrRamData_);
  releaseBig(data_);
  chrRamData_ = nullptr;
  data_ = nullptr;
  dataSize_ = 0;
  prg_ = nullptr;
  prgSize_ = 0;
  chrRom_ = nullptr;
  chrSize_ = 0;
  chrRam_ = false;
  battery_ = false;
  mapperId_ = 0;
}
