#pragma once

#include <cstdint>

namespace fam {

// 八个独立按键扫描，返回 common/keys.h 中的位组合。
class Pad {
 public:
  void begin();
  uint8_t scan() const;
};

}  // namespace fam
