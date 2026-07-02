#pragma once

#include <cstdint>

namespace fam {

// 简化版 2A03 音频单元：两个方波、三角波、噪声，支持帧序列与 IRQ。
class Apu {
 public:
  static constexpr uint32_t kCpuClock = 1789773;

  Apu();

  void reset();
  void setSampleRate(uint32_t rate) { sampleRate_ = rate; }
  void advance(uint32_t cpuCycles);
