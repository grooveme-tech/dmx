#pragma once
#include <Arduino.h>
#include "Device.h"

class MovingHeadBase : public Device {
public:
  using Device::Device;  // erbt Konstruktor von Device

  virtual void setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) = 0;
  virtual void setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) = 0;
  virtual void setPan(uint8_t value) = 0;
  virtual void setTilt(uint8_t value) = 0;
  virtual void setMasterDimmer(uint8_t value) = 0;
};
