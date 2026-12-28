#pragma once
#include <cstdint>
#include <cstring>

// What starts the clock.
enum class Mode : uint8_t {
  Fly,   // the first beam, after a run-up
  Beam,  // the first beam, from a standing start
};

inline const char* toText(Mode m) { return m == Mode::Fly ? "fly" : "beam"; }

inline bool fromText(const char* text, Mode& out) {
  for (Mode m : {Mode::Fly, Mode::Beam}) {
    if (strcmp(text, toText(m)) == 0) {
      out = m;
      return true;
    }
  }
  return false;
}
