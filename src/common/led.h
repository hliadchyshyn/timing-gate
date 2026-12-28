#pragma once
#include <Arduino.h>

#include "pins.h"

// The LED on the board. Meanings are listed in docs/wiring.md.
enum class Light : uint32_t { Searching = 0x000028, Ready = 0x003C00, Waiting = 0x0F0F0F, Blocked = 0x3C0000 };

inline void showLight(Light light) {
  const bool lit = light != Light::Searching || millis() / 300 % 2;  // searching blinks
  const uint32_t rgb = lit ? uint32_t(light) : 0;
  static uint32_t shown = 1;
  if (rgb == shown) return;
  shown = rgb;
  rgbLedWrite(pins::kLed, rgb >> 16, rgb >> 8 & 0xFF, rgb & 0xFF);
}
