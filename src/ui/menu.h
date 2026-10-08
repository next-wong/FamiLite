#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace fam {

class Canvas;
class Lcd;
class Pad;

// 启动画面、ROM 列表、音量设置与错误提示。
class Menu {
 public:
  Menu(Canvas& canvas, Lcd& lcd, Pad& pad, uint8_t& volume);

  void drawSplash();
  void drawLoading(const std::string& romPath);
  void drawError(const std::string& title, const std::string& detail);
  int run(const std::vector<std::string>& roms);

  bool volumeChanged() const { return volumeChanged_; }

 private:
  void drawList(const std::vector<std::string>& roms, int selected, int top);
  void drawNoRoms();
  void drawVolume();
  void runVolume();
  static std::string displayName(const std::string& path);
  static int centeredX(const char* text, uint8_t scale);

  Canvas& canvas_;
  Lcd& lcd_;
  Pad& pad_;
  uint8_t& volume_;
  bool volumeChanged_ = false;

  uint8_t navKey_ = 0;
  uint32_t navStart_ = 0;
  uint32_t navLast_ = 0;
};

}  // namespace fam
