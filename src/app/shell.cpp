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
