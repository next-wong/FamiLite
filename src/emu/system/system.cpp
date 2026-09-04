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
