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
