#pragma once

#include <cstdint>

namespace fam {

class Lcd;

// 菜单与提示界面的 RGB565 画布。
class Canvas {
 public:
  Canvas();
  ~Canvas();

  bool begin();
  void clear(uint16_t color);
  void fillRect(int x, int y, int w, int h, uint16_t color);
  void drawText(int x, int y, const char* text, uint16_t fg, uint16_t bg,
                uint8_t scale);
  void present(Lcd& lcd) const;

  int width() const;
  int height() const;

 private:
  uint16_t* pixels_ = nullptr;
};

}  // namespace fam
