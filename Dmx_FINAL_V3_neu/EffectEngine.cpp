#include "EffectEngine.h"
#include <math.h>

extern uint8_t gPanTiltColorAdjust[];

EffectEngine::EffectEngine(DmxController* ctrl) {
  controller = ctrl;
  currentEffect = EFFECT_NONE;
  currentMovement = NONE;
  lastUpdate = 0;
  step = 0;
  colorMasterDimmer = 1.0f;
}

void EffectEngine::applyEffect(EffectType type) {
  currentEffect = type;
  step = 0;
}

void EffectEngine::applyEffect(EffectType type, float color_intensity) {
  applyEffect(type);
}

void EffectEngine::setMovement(Movement mode) {
  currentMovement = mode;
}

void EffectEngine::setcolorMasterDimmer(float v) {
  colorMasterDimmer = constrain(v, 0.0f, 1.0f);
}

float EffectEngine::getcolorMasterDimmer() {
  return colorMasterDimmer;
}

void EffectEngine::update() {
  uint32_t now = millis();
  if (now - lastUpdate < 25) return;  // 40 Hz für flüssige Verläufe & Bewegungen
  lastUpdate = now;
  step++;

  // PAR-Farbeffekte nur berechnen, wenn aktiv (sonst steuert SceneManager die PARs)
  if (currentEffect != EFFECT_NONE) {
    switch (currentEffect) {
      case COLOR_FADE: updateColorFade(); break;
      case DIMMER_FADE: updateDimmerFade(); break;
      case COLOR_CHASE: updateColorChase(); break;
      case RAINBOW: updateRainbow(); break;
      default: break;
    }
  }

  // Bewegung ausführen, wenn manueller Movement-Mode (Taste 0) aktiv ist
  if (currentMovement != NONE) {
    updateMovement();
  }
}

void EffectEngine::updateColorFade() {
  float t = (millis() % 8000) / 8000.0f * TWO_PI;
  uint8_t r = (uint8_t)((sin(t) + 1.0f) * 127.0f * colorMasterDimmer);
  uint8_t g = (uint8_t)((sin(t + 2.094f) + 1.0f) * 127.0f * colorMasterDimmer);
  uint8_t b = (uint8_t)((sin(t + 4.188f) + 1.0f) * 127.0f * colorMasterDimmer);
  for (uint8_t i = 0; i < controller->parCount; i++) {
    controller->pars[i]->setColor(r, g, b, 0);
  }
}

void EffectEngine::updateDimmerFade() {
  float t = (millis() % 5000) / 5000.0f;
  float fade = (sin(t * TWO_PI) * 0.425f) + 0.575f;  // Atmet sanft zwischen 15% und 100%
  uint8_t r = (uint8_t)(255 * fade * colorMasterDimmer);
  uint8_t g = (uint8_t)(120 * fade * colorMasterDimmer);
  uint8_t b = (uint8_t)(220 * fade * colorMasterDimmer);
  for (uint8_t i = 0; i < controller->parCount; i++) {
    controller->pars[i]->setColor(r, g, b, 0);
  }
}

void EffectEngine::updateColorChase() {
  static uint8_t chaseIndex = 0;
  if (step % 7 != 0) return;  // ~175 ms pro Schritt
  chaseIndex = (chaseIndex + 1) % 4;

  const uint8_t colors[4][3] = {
    { 255, 0, 0 },
    { 0, 255, 180 },
    { 0, 60, 255 },
    { 255, 255, 255 }
  };
  for (uint8_t i = 0; i < controller->parCount; i++) {
    uint8_t idx = (i + chaseIndex) % 4;
    controller->pars[i]->setColor(
      (uint8_t)(colors[idx][0] * colorMasterDimmer),
      (uint8_t)(colors[idx][1] * colorMasterDimmer),
      (uint8_t)(colors[idx][2] * colorMasterDimmer),
      (idx == 3) ? (uint8_t)(180 * colorMasterDimmer) : 0);
  }
}

void EffectEngine::updateRainbow() {
  static uint16_t hue = 0;
  hue = (hue + 3) % 360;

  for (uint8_t k = 0; k < controller->parCount; k++) {
    uint16_t h = (hue + k * 45) % 360;
    float s = 1.0f;
    float v = colorMasterDimmer;

    int i = h / 60;
    float f = (h % 60) / 60.0f;
    float p = v * (1.0f - s);
    float q = v * (1.0f - f * s);
    float t = v * (1.0f - (1.0f - f) * s);

    float R = v, G = v, B = v;
    switch (i) {
      case 0: R = v; G = t; B = p; break;  // Repariert: t statt q für sauberes Gelb
      case 1: R = q; G = v; B = p; break;
      case 2: R = p; G = v; B = t; break;
      case 3: R = p; G = q; B = v; break;
      case 4: R = t; G = p; B = v; break;
      case 5: R = v; G = p; B = q; break;
    }
    controller->pars[k]->setColor((uint8_t)(R * 255), (uint8_t)(G * 255), (uint8_t)(B * 255), 0);
  }
}

void EffectEngine::updateMovement() {
  float t = millis() / 1000.0f;
  const float PAN_AMPL = 45.0f;
  const float TILT_AMPL = 25.0f;

  float PAN_CENTER = (float)gPanTiltColorAdjust[0];
  float TILT_CENTER = (float)gPanTiltColorAdjust[1];

  for (uint8_t i = 0; i < controller->mhCount; i++) {
    float dir = (i % 2 == 0) ? 1.0f : -1.0f;
    float pan = PAN_CENTER;
    float tilt = TILT_CENTER;

    switch (currentMovement) {
      case PAN_ONLY:
        pan = PAN_CENTER + dir * PAN_AMPL * sin(t * 1.4f);
        break;
      case TILT_ONLY:
        tilt = TILT_CENTER + dir * TILT_AMPL * sin(t * 1.6f);
        break;
      case CIRCLE:  // Gegenläufige Liegende Acht (Lissajous 1:2)
        pan = PAN_CENTER + dir * PAN_AMPL * sin(t * 1.2f);
        tilt = TILT_CENTER + TILT_AMPL * sin(t * 2.4f);
        break;
      default:
        break;
    }

    controller->mheads[i]->setPan((uint8_t)constrain(pan, 0.0f, 255.0f));
    controller->mheads[i]->setTilt((uint8_t)constrain(tilt, 0.0f, 255.0f));
  }
}
