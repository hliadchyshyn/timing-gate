#pragma once
#include <cstdint>

// The LED panel: four 8x8 MAX7219 modules in a row. Shows a time or nothing.
class Panel {
 public:
  void begin();
  void setBrightness(uint8_t level);  // 0-15
  void show(uint32_t ms);             // 0 = dark
  void update();

 private:
  void draw();
  uint32_t ms_ = 0;
  uint8_t brightness_ = 0;
  uint32_t drawnAt_ = 0;
};
