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
