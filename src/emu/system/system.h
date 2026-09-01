#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "../apu/apu.h"
#include "../cart/cart.h"
#include "../cpu/cpu.h"
#include "../ppu/ppu.h"

namespace fam {

// 整机总线：连接 CPU、PPU、APU、卡带、手柄与 2KB 内存。
class System : public CpuBus {
 public:
  System();
  ~System();
