#include "shell.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_timer.h>
#include <new>

#include "../../include/board_profile.h"
#include "../common/keys.h"
#include "../common/memory.h"
#include "../emu/system/system.h"

namespace fam {

Shell::Shell()
    : menu_(canvas_, lcd_, pad_, volume_) {}

void Shell::loadVolume() {
  Preferences prefs;
  if (prefs.begin("familite", true)) {
    volume_ = prefs.getUChar("vol", 80);
    prefs.end();
  }
  if (volume_ > 100) {
    volume_ = 100;
  }
}

void Shell::saveVolume() {
  Preferences prefs;
  if (prefs.begin("familite", false)) {
    prefs.putUChar("vol", volume_);
    prefs.end();
  }
}

void Shell::run() {
  Serial.begin(115200);
  delay(50);

  loadVolume();
  pad_.begin();
  lcd_.begin();
  canvas_.begin();
  audio_.begin();
  audio_.setVolume(volume_);

  menu_.drawSplash();
  delay(900);

  while (!store_.begin()) {
    menu_.drawError("SD CARD ERROR", "INSERT FAT32 CARD AND PRESS A");
  }

  for (;;) {
    const std::vector<std::string> roms = store_.listRoms();
    const int choice = menu_.run(roms);
    if (menu_.volumeChanged()) {
      audio_.setVolume(volume_);
      saveVolume();
    }
    if (choice >= 0 && choice < static_cast<int>(roms.size())) {
      audio_.setVolume(volume_);
      playGame(roms[choice]);
      saveVolume();
    }
    delay(20);
  }
}

void Shell::playGame(const std::string& romPath) {
  menu_.drawLoading(romPath);

  size_t romSize = 0;
  std::string error;
  uint8_t* romData = store_.loadRom(romPath, romSize, &error);
  if (romData == nullptr) {
    menu_.drawError("LOAD FAILED", error.empty() ? "cannot read rom" : error);
    return;
  }

  System* machine = new (std::nothrow) System();
  if (machine == nullptr) {
    releaseBig(romData);
    menu_.drawError("LOAD FAILED", "out of memory");
    return;
  }

  machine->setAudioRate(board::kAudioRate);
  if (!machine->loadRom(romData, romSize, &error)) {
    delete machine;
    menu_.drawError("LOAD FAILED", error.empty() ? "invalid rom" : error);
    return;
  }

  if (machine->cart().hasBattery()) {
    store_.loadBattery(romPath, machine->cart().saveRam(),
                       machine->cart().saveRamSize());
  }

  lcd_.fill(0x0000);
  audio_.flush();
  machine->setPad(0);

  constexpr int64_t kFramePeriodUs = 1000000 / 60;
  int64_t nextFrame = esp_timer_get_time();
  uint32_t comboStart = 0;
  bool comboActive = false;

  for (;;) {
    const uint8_t keys = pad_.scan();
    const bool combo =
        (keys & (kKeySelect | kKeyStart)) == (kKeySelect | kKeyStart);
    if (combo) {
      if (!comboActive) {
        comboActive = true;
        comboStart = millis();
      } else if (millis() - comboStart >= 700) {
        break;
      }
    } else {
      comboActive = false;
    }

    machine->setPad(keys);
    machine->runFrame();
    lcd_.drawGameFrame(machine->video());
    audio_.push(machine->audio(), machine->audioCount());

    nextFrame += kFramePeriodUs;
    const int64_t remain = nextFrame - esp_timer_get_time();
    if (remain > 1500) {
      const int32_t sleepMs = static_cast<int32_t>((remain - 1000) / 1000);
      if (sleepMs > 0) {
        vTaskDelay(pdMS_TO_TICKS(sleepMs));
      }
      const int64_t left = nextFrame - esp_timer_get_time();
      if (left > 0) {
        delayMicroseconds(static_cast<uint32_t>(left));
      }
    } else if (remain > 0) {
      delayMicroseconds(static_cast<uint32_t>(remain));
    } else {
      nextFrame = esp_timer_get_time();
      vTaskDelay(1);
    }
  }

  if (machine->cart().hasBattery()) {
    store_.saveBattery(romPath, machine->cart().saveRam(),
                       machine->cart().saveRamSize());
  }

  delete machine;
  audio_.flush();
  lcd_.fill(0x0000);

  // 等待退出组合键松开，避免菜单误触发
  while (pad_.scan() & (kKeySelect | kKeyStart)) {
    delay(10);
  }
  delay(50);
}

}  // namespace fam
