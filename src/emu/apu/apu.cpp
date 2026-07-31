#include "apu.h"

#include <cstring>

namespace fam {

const uint8_t Apu::kLengthTable[32] = {
    10, 254, 20, 2, 40, 4, 80, 6,
    160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22,
    192, 24, 72, 26, 16, 28, 32, 30};

const uint16_t Apu::kNoisePeriod[16] = {
    4, 8, 16, 32, 64, 96, 128, 160,
    202, 254, 380, 508, 762, 1016, 2034, 4068};

const uint8_t Apu::kTriangleSeq[32] = {
    15, 14, 13, 12, 11, 10, 9, 8,
    7, 6, 5, 4, 3, 2, 1, 0,
    0, 1, 2, 3, 4, 5, 6, 7,
    8, 9, 10, 11, 12, 13, 14, 15};

Apu::Apu() {
  reset();
}

void Apu::reset() {
  sampleAcc_ = 0;
  frameCycle_ = 0;
  halfCycle_ = false;
  fiveStep_ = false;
  irqInhibit_ = false;
  frameIrq_ = false;
  dc_ = 0;
  sampleCount_ = 0;

  pulse1_ = Pulse();
  pulse2_ = Pulse();
  triangle_ = Triangle();
  noise_ = Noise();
  std::memset(sampleBuf_, 0, sizeof(sampleBuf_));
}

void Apu::clockEnvelope(Pulse& p) {
  if (p.envStart) {
    p.envStart = false;
    p.envCounter = 15;
    p.envDivider = p.volume;
  } else if (p.envDivider > 0) {
    --p.envDivider;
  }
  if (p.envDivider == 0) {
    p.envDivider = p.volume;
    if (p.envCounter > 0) {
      --p.envCounter;
    } else if (p.halt) {
      p.envCounter = 15;
    }
  }
}

void Apu::clockEnvelopeNoise(Noise& n) {
  if (n.envStart) {
    n.envStart = false;
    n.envCounter = 15;
    n.envDivider = n.volume;
  } else if (n.envDivider > 0) {
    --n.envDivider;
  }
  if (n.envDivider == 0) {
    n.envDivider = n.volume;
    if (n.envCounter > 0) {
      --n.envCounter;
    } else if (n.halt) {
      n.envCounter = 15;
    }
  }
}

void Apu::clockSweep(Pulse& p) {
  if (p.sweepReload) {
    p.sweepCounter = p.sweepPeriod;
    p.sweepReload = false;
  } else if (p.sweepCounter > 0) {
    --p.sweepCounter;
  }

  if (p.sweepCounter == 0 && p.sweepEnable && p.sweepShift > 0) {
    const int change = p.period >> p.sweepShift;
    const int target = p.sweepNegate
                           ? static_cast<int>(p.period) - change - 1
                           : static_cast<int>(p.period) + change;
    if (target >= 0 && target <= 0x07FF && p.period >= 8) {
      p.period = static_cast<uint16_t>(target);
    }
    p.sweepCounter = p.sweepPeriod;
  }
}

void Apu::clockQuarterFrame() {
  clockEnvelope(pulse1_);
  clockEnvelope(pulse2_);
  clockEnvelopeNoise(noise_);

  if (triangle_.linearReload) {
    triangle_.linearCounter = triangle_.linearLoad;
  } else if (triangle_.linearCounter > 0) {
    --triangle_.linearCounter;
  }
  if (!triangle_.control) {
    triangle_.linearReload = false;
  }
}

void Apu::clockHalfFrame() {
  if (!pulse1_.halt && pulse1_.length > 0) {
    --pulse1_.length;
  }
  if (!pulse2_.halt && pulse2_.length > 0) {
    --pulse2_.length;
  }
  if (!triangle_.control && triangle_.length > 0) {
    --triangle_.length;
  }
  if (!noise_.halt && noise_.length > 0) {
    --noise_.length;
  }
  clockSweep(pulse1_);
  clockSweep(pulse2_);
}

void Apu::tickApuCycle() {
  auto tickPulseTimer = [](Pulse& p) {
    if (p.timer == 0) {
      p.timer = p.period;
      p.dutyPos = static_cast<uint8_t>((p.dutyPos + 1) & 0x07);
    } else {
      --p.timer;
    }
  };
  tickPulseTimer(pulse1_);
  tickPulseTimer(pulse2_);

  if (triangle_.timer == 0) {
    triangle_.timer = triangle_.period;
    triangle_.seqPos = static_cast<uint8_t>((triangle_.seqPos + 1) & 0x1F);
  } else {
    --triangle_.timer;
  }

  ++frameCycle_;
  if (frameCycle_ == 7457 || frameCycle_ == 22371) {
    clockQuarterFrame();
  }
  if (frameCycle_ == 14913) {
    clockHalfFrame();
  }

  if (fiveStep_) {
    if (frameCycle_ == 37281) {
      clockHalfFrame();
    }
    if (frameCycle_ >= 37282) {
      frameCycle_ = 0;
    }
  } else {
    if (frameCycle_ == 29829) {
      clockHalfFrame();
      if (!irqInhibit_) {
        frameIrq_ = true;
      }
    }
    if (frameCycle_ >= 29830) {
      frameCycle_ = 0;
    }
  }
}

void Apu::tickCpuCycle() {
  // 噪声定时器以 CPU 时钟递减
  if (noise_.timer == 0) {
    noise_.timer = static_cast<uint16_t>(noise_.period - 1);
    const uint16_t tap = noise_.mode
                             ? static_cast<uint16_t>(noise_.lfsr >> 6)
                             : static_cast<uint16_t>(noise_.lfsr >> 1);
    const uint16_t feedback =
        static_cast<uint16_t>((noise_.lfsr & 1) ^ (tap & 1));
    noise_.lfsr = static_cast<uint16_t>(
        (noise_.lfsr >> 1) | (feedback << 14));
  } else {
    --noise_.timer;
  }

  halfCycle_ = !halfCycle_;
  if (halfCycle_) {
    tickApuCycle();
  }

  sampleAcc_ += sampleRate_;
  if (sampleAcc_ >= kCpuClock) {
    sampleAcc_ -= kCpuClock;
    emitSample();
  }
}

void Apu::advance(uint32_t cpuCycles) {
  for (uint32_t i = 0; i < cpuCycles; ++i) {
    tickCpuCycle();
  }
}

uint8_t Apu::pulseOutput(const Pulse& p) const {
  if (!p.enabled || p.length == 0) {
    return 0;
  }
  if (p.period < 8) {
    return 0;
  }

  const int change = p.period >> p.sweepShift;
  const int target = p.sweepNegate
                         ? static_cast<int>(p.period) - change - 1
                         : static_cast<int>(p.period) + change;
  if (target > 0x07FF) {
    return 0;
  }

  static const uint8_t kDuty[4][8] = {
      {0, 1, 0, 0, 0, 0, 0, 0},
      {0, 1, 1, 0, 0, 0, 0, 0},
      {0, 1, 1, 1, 1, 0, 0, 0},
      {1, 0, 0, 1, 1, 1, 1, 1}};
  if (kDuty[p.duty & 0x03][p.dutyPos & 0x07] == 0) {
    return 0;
  }
  return p.constantVolume ? p.volume : p.envCounter;
}

uint8_t Apu::triangleOutput() const {
  if (!triangle_.enabled || triangle_.length == 0 ||
      triangle_.linearCounter == 0) {
    return 0;
  }
  if (triangle_.period < 2) {
    return 7;
  }
  return kTriangleSeq[triangle_.seqPos & 0x1F];
}

uint8_t Apu::noiseOutput() const {
  if (!noise_.enabled || noise_.length == 0) {
    return 0;
  }
  if ((noise_.lfsr & 1) == 0) {
    return 0;
  }
  return noise_.constantVolume ? noise_.volume : noise_.envCounter;
}

void Apu::emitSample() {
  const int mix = static_cast<int>(pulseOutput(pulse1_)) +
                  static_cast<int>(pulseOutput(pulse2_)) +
                  static_cast<int>(triangleOutput()) +
                  static_cast<int>(noiseOutput());
  const int32_t raw = static_cast<int32_t>(mix) * 400;
  dc_ += (raw - dc_) >> 8;
  int32_t out = raw - dc_;
  if (out > 32767) {
    out = 32767;
  } else if (out < -32768) {
    out = -32768;
  }
  if (sampleCount_ < kMaxSamples) {
    sampleBuf_[sampleCount_++] = static_cast<int16_t>(out);
  }
}

void Apu::write(uint16_t reg, uint8_t value) {
  switch (reg) {
    case 0x4000:
      pulse1_.duty = static_cast<uint8_t>((value >> 6) & 0x03);
      pulse1_.halt = (value & 0x20) != 0;
      pulse1_.constantVolume = (value & 0x10) != 0;
      pulse1_.volume = static_cast<uint8_t>(value & 0x0F);
      break;
    case 0x4001:
      pulse1_.sweepEnable = (value & 0x80) != 0;
      pulse1_.sweepPeriod = static_cast<uint8_t>((value >> 4) & 0x07);
      pulse1_.sweepNegate = (value & 0x08) != 0;
      pulse1_.sweepShift = static_cast<uint8_t>(value & 0x07);
      pulse1_.sweepReload = true;
      break;
    case 0x4002:
      pulse1_.period = static_cast<uint16_t>((pulse1_.period & 0x0700) | value);
      break;
    case 0x4003:
      pulse1_.period = static_cast<uint16_t>((pulse1_.period & 0x00FF) |
                                             ((value & 0x07) << 8));
      pulse1_.lengthLoad = static_cast<uint8_t>((value >> 3) & 0x1F);
      if (pulse1_.enabled) {
        pulse1_.length = kLengthTable[pulse1_.lengthLoad];
      }
      pulse1_.dutyPos = 0;
      pulse1_.envStart = true;
      break;

    case 0x4004:
      pulse2_.duty = static_cast<uint8_t>((value >> 6) & 0x03);
      pulse2_.halt = (value & 0x20) != 0;
      pulse2_.constantVolume = (value & 0x10) != 0;
      pulse2_.volume = static_cast<uint8_t>(value & 0x0F);
      break;
    case 0x4005:
      pulse2_.sweepEnable = (value & 0x80) != 0;
      pulse2_.sweepPeriod = static_cast<uint8_t>((value >> 4) & 0x07);
      pulse2_.sweepNegate = (value & 0x08) != 0;
      pulse2_.sweepShift = static_cast<uint8_t>(value & 0x07);
      pulse2_.sweepReload = true;
      break;
    case 0x4006:
      pulse2_.period = static_cast<uint16_t>((pulse2_.period & 0x0700) | value);
      break;
    case 0x4007:
      pulse2_.period = static_cast<uint16_t>((pulse2_.period & 0x00FF) |
                                             ((value & 0x07) << 8));
      pulse2_.lengthLoad = static_cast<uint8_t>((value >> 3) & 0x1F);
      if (pulse2_.enabled) {
        pulse2_.length = kLengthTable[pulse2_.lengthLoad];
      }
      pulse2_.dutyPos = 0;
      pulse2_.envStart = true;
      break;

    case 0x4008:
      triangle_.control = (value & 0x80) != 0;
      triangle_.linearLoad = static_cast<uint8_t>(value & 0x7F);
      break;
    case 0x400A:
      triangle_.period =
          static_cast<uint16_t>((triangle_.period & 0x0700) | value);
      break;
    case 0x400B:
      triangle_.period = static_cast<uint16_t>((triangle_.period & 0x00FF) |
                                               ((value & 0x07) << 8));
      triangle_.lengthLoad = static_cast<uint8_t>((value >> 3) & 0x1F);
      if (triangle_.enabled) {
        triangle_.length = kLengthTable[triangle_.lengthLoad];
      }
      triangle_.linearReload = true;
      break;

    case 0x400C:
      noise_.halt = (value & 0x20) != 0;
      noise_.constantVolume = (value & 0x10) != 0;
      noise_.volume = static_cast<uint8_t>(value & 0x0F);
      break;
    case 0x400E:
      noise_.mode = (value & 0x80) != 0;
      noise_.period = kNoisePeriod[value & 0x0F];
      break;
    case 0x400F:
      noise_.lengthLoad = static_cast<uint8_t>((value >> 3) & 0x1F);
      if (noise_.enabled) {
        noise_.length = kLengthTable[noise_.lengthLoad];
      }
      noise_.envStart = true;
      break;

    case 0x4015: {
      pulse1_.enabled = (value & 0x01) != 0;
      pulse2_.enabled = (value & 0x02) != 0;
      triangle_.enabled = (value & 0x04) != 0;
      noise_.enabled = (value & 0x08) != 0;

      if (pulse1_.enabled) {
        if (pulse1_.length == 0) {
          pulse1_.length = kLengthTable[pulse1_.lengthLoad];
        }
      } else {
        pulse1_.length = 0;
      }
      if (pulse2_.enabled) {
        if (pulse2_.length == 0) {
          pulse2_.length = kLengthTable[pulse2_.lengthLoad];
        }
      } else {
        pulse2_.length = 0;
      }
      if (triangle_.enabled) {
        if (triangle_.length == 0) {
          triangle_.length = kLengthTable[triangle_.lengthLoad];
        }
      } else {
        triangle_.length = 0;
      }
      if (noise_.enabled) {
        if (noise_.length == 0) {
          noise_.length = kLengthTable[noise_.lengthLoad];
        }
      } else {
        noise_.length = 0;
      }
      break;
    }

    case 0x4017:
      fiveStep_ = (value & 0x80) != 0;
      irqInhibit_ = (value & 0x40) != 0;
      frameCycle_ = 0;
      if (irqInhibit_) {
        frameIrq_ = false;
      }
      if (fiveStep_) {
        clockQuarterFrame();
        clockHalfFrame();
      }
      break;

    default:
      break;
  }
}

uint8_t Apu::readStatus() {
  uint8_t value = 0;
  if (pulse1_.length > 0) {
    value |= 0x01;
  }
  if (pulse2_.length > 0) {
    value |= 0x02;
  }
  if (triangle_.length > 0) {
    value |= 0x04;
  }
  if (noise_.length > 0) {
    value |= 0x08;
  }
  if (frameIrq_) {
    value |= 0x40;
  }
  frameIrq_ = false;
  return value;
}

}  // namespace fam
