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

bool AudioOut::begin() {
  if (!board::kAudioEnabled) {
    return false;
  }
  if (ready_) {
    return true;
  }

  i2s_config_t cfg = {};
  cfg.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = board::kAudioRate;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_I2S_MSB;
  cfg.intr_alloc_flags = ESP_INTR_FLAG_LEVEL1;
  cfg.dma_buf_count = 6;
  cfg.dma_buf_len = 256;
  cfg.use_apll = false;
  cfg.tx_desc_auto_clear = true;
