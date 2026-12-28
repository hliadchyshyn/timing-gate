#pragma once
#include <ArduinoJson.h>

#include <cstdint>
#include <string>

#include "mode.h"

// What the user has chosen, kept in one JSON file.
struct Config {
  uint32_t session = 1;
  uint16_t distance = 30;  // metres
  Mode mode = Mode::Fly;

  uint32_t timeoutMs = 30000;  // a run without a finish is dropped after this
  uint32_t pauseMs = 2000;     // from a finish until the next start counts
  uint8_t brightness = 4;      // of the panel, 0-15
  bool invert = false;         // the sensors report blocked and clear the other way round
  std::string ssid = "TimingGate";
  std::string password = "timinggate";

  // Nobody covers a metre in 70 ms, so an earlier finish is not the runner.
  uint32_t minimumMs() const { return distance * 70u; }

  // Takes the fields present in json. On a bad value changes nothing and
  // returns a message for the user, otherwise nullptr.
  const char* update(JsonObjectConst json);
  void write(JsonObject json) const;
};
