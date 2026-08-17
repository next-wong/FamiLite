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
