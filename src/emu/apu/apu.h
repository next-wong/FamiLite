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

  void write(uint16_t reg, uint8_t value);
  uint8_t readStatus();

  bool irqActive() const { return frameIrq_ && !irqInhibit_; }

  const int16_t* samples() const { return sampleBuf_; }
  uint16_t sampleCount() const { return sampleCount_; }
  void clearSamples() { sampleCount_ = 0; }

 private:
  struct Pulse {
    bool enabled = false;
    uint8_t duty = 0;
    bool halt = false;
    bool constantVolume = false;
    uint8_t volume = 0;
    bool sweepEnable = false;
    uint8_t sweepPeriod = 0;
    bool sweepNegate = false;
    uint8_t sweepShift = 0;
    bool sweepReload = false;
    uint16_t period = 0;
    uint16_t timer = 0;
    uint8_t dutyPos = 0;
    uint8_t length = 0;
    uint8_t lengthLoad = 0;
    uint8_t envCounter = 0;
    uint8_t envDivider = 0;
    bool envStart = false;
    uint8_t sweepCounter = 0;
  };

  struct Triangle {
    bool enabled = false;
    bool control = false;
    uint8_t linearLoad = 0;
    uint8_t linearCounter = 0;
    bool linearReload = false;
    uint16_t period = 0;
    uint16_t timer = 0;
    uint8_t seqPos = 0;
    uint8_t length = 0;
    uint8_t lengthLoad = 0;
  };

  struct Noise {
    bool enabled = false;
    bool halt = false;
    bool constantVolume = false;
    uint8_t volume = 0;
    bool mode = false;
    uint16_t period = 4;
    uint16_t timer = 0;
    uint16_t lfsr = 1;
    uint8_t length = 0;
    uint8_t lengthLoad = 0;
    uint8_t envCounter = 0;
    uint8_t envDivider = 0;
    bool envStart = false;
  };

  void tickCpuCycle();
  void tickApuCycle();
  void clockQuarterFrame();
  void clockHalfFrame();
  void clockEnvelope(Pulse& p);
  void clockEnvelopeNoise(Noise& n);
  void clockSweep(Pulse& p);
  void emitSample();

  uint8_t pulseOutput(const Pulse& p) const;
  uint8_t triangleOutput() const;
  uint8_t noiseOutput() const;

  static const uint8_t kLengthTable[32];
  static const uint16_t kNoisePeriod[16];
  static const uint8_t kTriangleSeq[32];

  uint32_t sampleRate_ = 16000;
  uint32_t sampleAcc_ = 0;
  uint32_t frameCycle_ = 0;
  bool halfCycle_ = false;
  bool fiveStep_ = false;
  bool irqInhibit_ = false;
  bool frameIrq_ = false;
  int32_t dc_ = 0;

  Pulse pulse1_;
  Pulse pulse2_;
  Triangle triangle_;
  Noise noise_;

  static constexpr int kMaxSamples = 1024;
  int16_t sampleBuf_[kMaxSamples];
  uint16_t sampleCount_ = 0;
};

}  // namespace fam
