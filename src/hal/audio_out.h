#pragma once

#include <Arduino.h>
#include <cstddef>
#include <cstdint>

namespace fam {

// I2S 音频输出：主循环写入单声道采样，后台任务负责扩声道与播放。
class AudioOut {
 public:
  AudioOut();

  bool begin();
  void setVolume(uint8_t percent);
  uint8_t volume() const { return volume_; }
  void push(const int16_t* samples, size_t count);
  void flush();
