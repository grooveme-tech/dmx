#pragma once
#ifndef MOVINGHEAD_H
#define MOVINGHEAD_H
#include <Arduino.h>
#include <DmxSimple.h>
#include "MovingHeadBase.h"   // <— statt Device.h!

class MovingHead : public MovingHeadBase {   // <— erbt jetzt korrekt
public:
  explicit MovingHead(uint16_t address);
  void setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) override;
  void setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) override;
  void setPan(uint8_t value) override;
  void setTilt(uint8_t value) override;
  void setMasterDimmer(uint8_t value) override;
  void writeDMX() override;

private:
  uint8_t r_, g_, b_, w_, pan_, tilt_;
};
#endif

