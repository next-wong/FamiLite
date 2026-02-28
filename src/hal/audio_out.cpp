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

  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = board::kAudioBclk;
  pins.ws_io_num = board::kAudioLrc;
  pins.data_out_num = board::kAudioData;
  pins.data_in_num = I2S_PIN_NO_CHANGE;

  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) {
    return false;
  }
  if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) {
    i2s_driver_uninstall(I2S_NUM_0);
    return false;
  }
  i2s_set_clk(I2S_NUM_0, board::kAudioRate, I2S_BITS_PER_SAMPLE_16BIT,
              I2S_CHANNEL_STEREO);
  i2s_zero_dma_buffer(I2S_NUM_0);

  if (xTaskCreatePinnedToCore(taskEntry, "audio_out", 4096, this, 5, &task_,
                              0) != pdPASS) {
    i2s_driver_uninstall(I2S_NUM_0);
    return false;
  }

  ready_ = true;
  return true;
}

void AudioOut::taskEntry(void* arg) {
  static_cast<AudioOut*>(arg)->runTask();
}

void AudioOut::runTask() {
  int16_t mono[128];
  int16_t stereo[256];

  for (;;) {
    const uint32_t available = (head_ - tail_) & kRingMask;
    const size_t take = available > 128 ? 128 : available;
    for (size_t i = 0; i < take; ++i) {
      mono[i] = ring_[tail_];
      tail_ = (tail_ + 1) & kRingMask;
    }
    for (size_t i = take; i < 128; ++i) {
      mono[i] = 0;
    }

    const int32_t vol = static_cast<int32_t>(volume_);
    for (int i = 0; i < 128; ++i) {
      int32_t value = static_cast<int32_t>(mono[i]) * vol / 100;
      if (value > 32767) {
        value = 32767;
      } else if (value < -32768) {
        value = -32768;
      }
      stereo[i * 2] = static_cast<int16_t>(value);
      stereo[i * 2 + 1] = static_cast<int16_t>(value);
    }

    size_t written = 0;
    i2s_write(I2S_NUM_0, stereo, sizeof(stereo), &written, portMAX_DELAY);
  }
}

void AudioOut::push(const int16_t* samples, size_t count) {
  if (!ready_ || samples == nullptr) {
    return;
  }
  for (size_t i = 0; i < count; ++i) {
    const uint32_t next = (head_ + 1) & kRingMask;
    if (next == tail_) {
      break;
    }
    ring_[head_] = samples[i];
    head_ = next;
  }
}

void AudioOut::flush() {
  tail_ = head_;
}

}  // namespace fam
