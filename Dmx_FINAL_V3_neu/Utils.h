#pragma once
#include <Arduino.h>

// DMX
#define DMX_PIN 3

// Taster (gegen GND, INPUT_PULLUP)
const uint8_t BUTTON_PINS[8] = { 4, 7, 9, 8, 6, 5, 11, 10 };

// DMX-Adressen
#define PAR1_ADDR 10
#define PAR2_ADDR 20
#define PAR3_ADDR 30
#define PAR4_ADDR 40
#define MH1_ADDR 50
#define MH2_ADDR 70
#define MH3_ADDR 90
#define MH4_ADDR 110

// Szenen & Modi
enum Movement {
  NONE = 0,
  PAN_ONLY = 1,
  TILT_ONLY = 2,
  CIRCLE = 3
};

enum EffectType {
  EFFECT_NONE = 0,
  COLOR_FADE,
  DIMMER_FADE,
  COLOR_CHASE,
  RAINBOW
};
