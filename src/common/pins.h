#pragma once
#include <cstdint>

// Wiring, see docs/wiring.md. ESP32-S3 N16R8 board.
namespace pins {
constexpr uint8_t kBootButton = 0;  // on the board
constexpr uint8_t kBattery = 1;     // through a 100k + 100k divider
constexpr uint8_t kBeam = 4;        // sensor's black wire, through a Schottky diode
constexpr uint8_t kLed = 48;        // on the board; some have it on 38

// Finish gate only
constexpr uint8_t kBuzzer = 5;
constexpr uint8_t kPanelCs = 10;
constexpr uint8_t kPanelData = 11;
constexpr uint8_t kPanelClock = 12;
}  // namespace pins
