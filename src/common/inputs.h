#pragma once
#include <Arduino.h>
#include <freertos/queue.h>

#include "beam_filter.h"

// The beam sensor. Changes are stamped in an interrupt, to the microsecond.
class BeamInput {
 public:
  void begin(uint8_t pin);
  void setInverted(bool inverted) { inverted_ = inverted; }
  // Call on every loop, before asking the filter anything.
  BeamFilter& update();

 private:
  struct Change {
    uint64_t at;
    bool low;
  };
  static void onChange(void* self);
  // The E3F-R2N1 pulls the wire low while the beam is blocked.
  bool isBlocked(bool low) const { return low != inverted_; }

  uint8_t pin_ = 0;
  volatile bool inverted_ = false;
  QueueHandle_t changes_ = nullptr;
  BeamFilter filter_;
};

// The BOOT button: stands in for the beam on the bench.
class Button {
 public:
  void begin(uint8_t pin);
  bool pressed();  // true once per press

 private:
  uint8_t pin_ = 0;
  bool down_ = false;
  uint32_t changedAt_ = 0;
};

// Battery voltage, or 0 if the divider isn't wired. Measured once a second.
uint16_t batteryMv();
