#include "DmxController.h"

void DmxController::init() {
  DmxSimple.usePin(DMX_PIN);
  DmxSimple.maxChannel(129);  // genug Platz für 4 MHs und 4 PARs
  deviceCount = parCount = mhCount = 0;
}

void DmxController::addParDevice(ParDevice* dev) {
  if (deviceCount < MAX_DEVICES && parCount < MAX_PARS) {
    devices[deviceCount++] = dev;
    pars[parCount++] = dev;
  }
}

void DmxController::addMovingHead(MovingHeadBase* dev) {  // <— genau gleiche Signatur wie im Header!
  if (deviceCount < MAX_DEVICES && mhCount < MAX_MH) {
    devices[deviceCount++] = dev;
    mheads[mhCount++] = dev;
  }
}

void DmxController::updateDevices() {
  for (uint8_t i = 0; i < deviceCount; i++) {
    devices[i]->writeDMX();
  }
}
