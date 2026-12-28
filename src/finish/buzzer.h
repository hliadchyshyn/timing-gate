#pragma once
#include <Arduino.h>

#include "pins.h"

// An active buzzer module that sounds while its input is low.
class Buzzer {
 public:
  void begin() {
    digitalWrite(pins::kBuzzer, HIGH);  // silent before the pin becomes an output
    pinMode(pins::kBuzzer, OUTPUT);
    digitalWrite(pins::kBuzzer, HIGH);
  }

  // Equal beeps with equal gaps.
  void beep(uint8_t count, uint16_t lengthMs) {
    startedAt_ = millis();
    lengthMs_ = lengthMs;
    parts_ = count * 2 - 1;
  }

  void update() {
    if (!parts_) return;
    const uint32_t part = (millis() - startedAt_) / lengthMs_;
    if (part >= parts_) parts_ = 0;
    digitalWrite(pins::kBuzzer, parts_ && part % 2 == 0 ? LOW : HIGH);
  }

 private:
  uint32_t startedAt_ = 0;
  uint16_t lengthMs_ = 1;
  uint8_t parts_ = 0;  // beeps and gaps, 0 = silent
};
