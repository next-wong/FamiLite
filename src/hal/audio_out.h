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

 private:
  static constexpr uint32_t kRingSize = 4096;
  static constexpr uint32_t kRingMask = kRingSize - 1;

  static void taskEntry(void* arg);
  void runTask();

  volatile uint32_t head_ = 0;
  volatile uint32_t tail_ = 0;
  int16_t ring_[kRingSize];
  volatile uint8_t volume_ = 80;
  bool ready_ = false;
  TaskHandle_t task_ = nullptr;
};

}  // namespace fam
