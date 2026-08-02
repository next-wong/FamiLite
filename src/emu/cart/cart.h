#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace fam {

enum class Mirroring : uint8_t {
  Horizontal,
  Vertical,
  Single0,
  Single1
};
