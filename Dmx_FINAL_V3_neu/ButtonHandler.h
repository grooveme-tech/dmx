#pragma once
#include "Utils.h"
#include <Arduino.h>

class ButtonHandler {
public:
  void init();
  void update();
  bool wasPressed(uint8_t index);
  bool isPressed(uint8_t index);  // neu: liefert aktuellen Zustand (gedrückt/gehalten)
private:
  bool lastState[8];
  uint32_t lastDebounce[8];
  bool pressed[8];
};
