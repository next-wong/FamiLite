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

uint8_t Pad::scan() const {
  uint8_t state = 0;
  if (digitalRead(board::kKeyUp) == LOW) {
    state |= kKeyUp;
  }
  if (digitalRead(board::kKeyDown) == LOW) {
    state |= kKeyDown;
  }
  if (digitalRead(board::kKeyLeft) == LOW) {
    state |= kKeyLeft;
  }
  if (digitalRead(board::kKeyRight) == LOW) {
    state |= kKeyRight;
  }
  if (digitalRead(board::kKeyA) == LOW) {
    state |= kKeyA;
  }
  if (digitalRead(board::kKeyB) == LOW) {
    state |= kKeyB;
  }
  if (digitalRead(board::kKeyStart) == LOW) {
    state |= kKeyStart;
  }
  if (digitalRead(board::kKeySelect) == LOW) {
    state |= kKeySelect;
  }
  return state;
}

}  // namespace fam
