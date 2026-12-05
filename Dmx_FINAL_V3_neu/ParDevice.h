#ifndef PARDEVICE_H
#define PARDEVICE_H

#include <Arduino.h>
#include "Device.h"

class ParDevice : public Device {
public:
    explicit ParDevice(uint8_t startAddr);

    void setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w);
    void setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity);

    void writeDMX() override;

private:
    uint8_t r_, g_, b_, w_;
};

#endif
