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
