#pragma once
#include <DmxSimple.h>
#include "Utils.h"
#include "Device.h"
#include "ParDevice.h"
#include "MovingHeadBase.h"   // <— Basisklasse einbinden
#include "MovingHead.h"
#include "MovingHeadV2.h"

#define MAX_DEVICES 8
#define MAX_PARS 4
#define MAX_MH 4

class DmxController {
public:
  void init();
  void updateDevices();

  // --- Geräte-Speicher ---
  Device* devices[MAX_DEVICES];
  uint8_t deviceCount = 0;

  ParDevice* pars[MAX_PARS];
  uint8_t parCount = 0;

  MovingHeadBase* mheads[MAX_MH];   // <— Basistyp für beide MH-Klassen
  uint8_t mhCount = 0;

  // --- Geräte hinzufügen ---
  void addParDevice(ParDevice* dev);
  void addMovingHead(MovingHeadBase* dev);   // <— Signatur angepasst!
};

