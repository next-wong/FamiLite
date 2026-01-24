#include "pad.h"

#include <Arduino.h>

#include "../../include/board_profile.h"
#include "../common/keys.h"

namespace fam {

void Pad::begin() {
  const int pins[] = {
      board::kKeyUp, board::kKeyDown, board::kKeyLeft, board::kKeyRight,
      board::kKeyA, board::kKeyB, board::kKeyStart, board::kKeySelect};
  for (int pin : pins) {
    pinMode(pin, INPUT_PULLUP);
  }
}
