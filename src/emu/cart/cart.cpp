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

void Cart::resetMapper() {
  mmcShift_ = 0;
  mmcCount_ = 0;
  mmcCtrl_ = 0x0C;
  mmcChr0_ = 0;
  mmcChr1_ = 0;
  mmcPrg_ = 0;
  uxPrg_ = 0;
  cnChr_ = 0;
  axPrg_ = 0;
  axMirror_ = false;
  mirror_ = headerMirror_;
  if (mapperId_ == 7) {
    mirror_ = Mirroring::Single0;
  }
}

void Cart::reset() {
  std::memset(prgRam_, 0, sizeof(prgRam_));
  resetMapper();
}

bool Cart::mount(uint8_t* data, size_t size, std::string* error) {
  unmount();
  if (error) {
    error->clear();
  }

  auto fail = [&](const char* message) {
    if (error) {
      *error = message;
    }
    releaseBig(data);
    return false;
  };

  if (data == nullptr || size < 16) {
    return fail("file too small");
  }
  if (data[0] != 'N' || data[1] != 'E' || data[2] != 'S' || data[3] != 0x1A) {
    return fail("not an iNES file");
  }

  const uint8_t* header = data;
  const uint8_t prgBanks = header[4];
  const uint8_t chrBanks = header[5];
  const uint8_t flags6 = header[6];
  const uint8_t flags7 = header[7];
