#pragma once
#include "Utils.h"
#include "DmxController.h"

class EffectEngine {
public:
  EffectEngine(DmxController* ctrl);
  void update();

  void applyEffect(EffectType type);
  void applyEffect(EffectType type, float color_intensity);
  void setMovement(Movement mode);

  void setcolorMasterDimmer(float value);
  float getcolorMasterDimmer();

private:
  void updateColorFade();
  void updateDimmerFade();
  void updateColorChase();
  void updateRainbow();
  void updateMovement();

  DmxController* controller;
  EffectType currentEffect;
  Movement currentMovement;

  uint32_t lastUpdate;
  uint16_t step;
  float colorMasterDimmer;
};
