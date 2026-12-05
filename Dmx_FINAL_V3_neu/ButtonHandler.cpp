#include "ButtonHandler.h"
#include "Utils.h"
#include <Arduino.h>

// Entprellzeit in Millisekunden
static const unsigned long debounceDelay = 30;

void ButtonHandler::init() {
  // Alle Taster-Pins als Eingänge mit internem Pull-Up konfigurieren
  for (int i = 0; i < 8; i++) {
    pinMode(BUTTON_PINS[i], INPUT_PULLUP);
    lastState[i] = HIGH;
    pressed[i] = false;
    lastDebounce[i] = 0;
  }
}

void ButtonHandler::update() {
  static bool lastStateLocal[8] = { HIGH, HIGH, HIGH, HIGH, HIGH, HIGH, HIGH, HIGH };
  static unsigned long lastChange[8] = { 0 };
  unsigned long now = millis();

  // Alle acht Taster nacheinander prüfen
  for (int i = 0; i < 8; i++) {
    bool reading = digitalRead(BUTTON_PINS[i]);

    // Entprellung: nur prüfen, wenn sich der Zustand geändert hat
    // und die letzte Änderung länger als debounceDelay her ist
    if (reading != lastStateLocal[i] && (now - lastChange[i]) > debounceDelay) {
      lastChange[i] = now;

      // Flanken-Erkennung: von HIGH -> LOW
      if (lastStateLocal[i] == HIGH && reading == LOW) {
        pressed[i] = true;  // Einmaliges Auslösen
      }

      // Aktuellen Zustand merken
      lastStateLocal[i] = reading;
    }
  }
}

bool ButtonHandler::wasPressed(uint8_t index) {
  if (index >= 8) return false;
  if (pressed[index]) {
    pressed[index] = false;  // Rücksetzen nach dem Abfragen
    return true;
  }
  return false;
}

// Liefert TRUE, solange der Taster gedrückt gehalten wird
bool ButtonHandler::isPressed(uint8_t index) {
  if (index >= 8) return false;
  return (digitalRead(BUTTON_PINS[index]) == LOW);
}
