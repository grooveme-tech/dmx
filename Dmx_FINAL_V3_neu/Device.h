#pragma once
#include "Utils.h"

class Device {
public:
  Device(uint16_t startAddr)
    : addr(startAddr) {}
  virtual void writeDMX() = 0;
  uint16_t addr;
};
