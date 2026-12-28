#include "inputs.h"

#include <esp_timer.h>

#include "pins.h"

void BeamInput::begin(uint8_t pin) {
  pin_ = pin;
  changes_ = xQueueCreate(64, sizeof(Change));
  pinMode(pin, INPUT_PULLUP);
  attachInterruptArg(pin, onChange, this, CHANGE);
}

void IRAM_ATTR BeamInput::onChange(void* self) {
  auto* input = static_cast<BeamInput*>(self);
  const Change change{uint64_t(esp_timer_get_time()), gpio_get_level(gpio_num_t(input->pin_)) == 0};
  BaseType_t woken = pdFALSE;
  xQueueSendFromISR(input->changes_, &change, &woken);
  portYIELD_FROM_ISR(woken);
}

BeamFilter& BeamInput::update() {
  Change change;
  while (xQueueReceive(changes_, &change, 0)) filter_.set(isBlocked(change.low), change.at);
  // Also covers the state at power-on, a new setInverted() and a lost interrupt.
  const uint64_t now = esp_timer_get_time();
  const bool low = digitalRead(pin_) == LOW;
  if (uxQueueMessagesWaiting(changes_) == 0) filter_.set(isBlocked(low), now);
  return filter_;
}

void Button::begin(uint8_t pin) {
  pin_ = pin;
  pinMode(pin, INPUT_PULLUP);
}

bool Button::pressed() {
  constexpr uint32_t kBounceMs = 30;
  const bool down = digitalRead(pin_) == LOW;
  if (down == down_ || millis() - changedAt_ < kBounceMs) return false;
  down_ = down;
  changedAt_ = millis();
  return down;
}

uint16_t batteryMv() {
  constexpr int kReadings = 16;
  constexpr uint32_t kNothingWired = 2500;  // a protected 18650 switches off above this
  static uint32_t measuredAt = 0;
  static uint16_t result = 0;
  if (measuredAt && millis() - measuredAt < 1000) return result;
  measuredAt = millis();
  uint32_t total = 0;
  for (int i = 0; i < kReadings; i++) total += analogReadMilliVolts(pins::kBattery);
  const uint32_t mv = total / kReadings * 2;  // the divider halves it
  result = mv < kNothingWired ? 0 : (mv + 25) / 50 * 50;  // steps of 50, so it doesn't flicker
  return result;
}
