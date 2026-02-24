#include "audio_out.h"

#include <driver/i2s.h>

#include "../../include/board_profile.h"

namespace fam {

AudioOut::AudioOut() {
  for (uint32_t i = 0; i < kRingSize; ++i) {
    ring_[i] = 0;
  }
}

void AudioOut::setVolume(uint8_t percent) {
  volume_ = percent > 100 ? 100 : percent;
}
