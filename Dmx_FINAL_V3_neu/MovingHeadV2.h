#pragma once
#ifndef MOVINGHEAD_V2_H
#define MOVINGHEAD_V2_H

#include <Arduino.h>
#include <DmxSimple.h>
#include "MovingHeadBase.h"   // Basisklasse

class MovingHeadV2 : public MovingHeadBase {
public:
  explicit MovingHeadV2(uint16_t address);
  void setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) override;
  void setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) override;
  void setPan(uint8_t value) override;
  void setTilt(uint8_t value) override;
  void setMasterDimmer(uint8_t value) override;
  void writeDMX() override;

private:
  uint8_t r_, g_, b_, w_, pan_, tilt_;
  uint8_t masterDimmer_;
};

#endif
