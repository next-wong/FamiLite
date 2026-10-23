#pragma once

#include <cstdint>
#include <string>

#include "../hal/audio_out.h"
#include "../hal/lcd.h"
#include "../hal/pad.h"
#include "../hal/rom_store.h"
#include "../ui/canvas.h"
#include "../ui/menu.h"

namespace fam {

// 负责启动流程、SD 卡重试、ROM 选择与游戏主循环。
class Shell {
 public:
  Shell();

  void run();

 private:
  void loadVolume();
  void saveVolume();
  void playGame(const std::string& romPath);

  Lcd lcd_;
  Pad pad_;
  AudioOut audio_;
  RomStore store_;
  Canvas canvas_;
  uint8_t volume_ = 80;
  Menu menu_;
};

}  // namespace fam
