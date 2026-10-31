#include <Arduino.h>

#include "app/shell.h"

void setup() {
  static fam::Shell shell;
  shell.run();
}

void loop() {
  delay(1000);
}
