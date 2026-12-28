#include "panel.h"

#include <MD_MAX72xx.h>
#include <MD_Parola.h>

#include "finish_gate.h"
#include "pins.h"

// Mirrored or scrambled digits: try PAROLA_HW or GENERIC_HW here.
static constexpr auto kModule = MD_MAX72XX::FC16_HW;
// Naming the data and clock pins selects software SPI. It is slow, which suits
// jumper wires better than the 8 MHz of the hardware port.
static MD_Parola display(kModule, pins::kPanelData, pins::kPanelClock, pins::kPanelCs, 4);

void Panel::begin() {
  display.begin();
  display.setTextAlignment(PA_CENTER);
  draw();
}

void Panel::setBrightness(uint8_t level) {
  brightness_ = level;
  draw();
}

void Panel::show(uint32_t ms) {
  ms_ = ms;
  draw();
}

void Panel::draw() {
  drawnAt_ = millis();
  // The chips can't be read back, and noise on the wires can upset any of
  // these, so every drawing sets them again.
  MD_MAX72XX& chips = *display.getGraphicObject();
  chips.control(MD_MAX72XX::SHUTDOWN, MD_MAX72XX::OFF);
  chips.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
  chips.control(MD_MAX72XX::DECODE, MD_MAX72XX::OFF);
  chips.control(MD_MAX72XX::SCANLIMIT, ROW_SIZE - 1);
  chips.control(MD_MAX72XX::INTENSITY, brightness_);
  if (ms_) display.print(formatTime(ms_).c_str());
  else display.displayClear();
}

void Panel::update() {
  if (millis() - drawnAt_ >= 1000) draw();
}
