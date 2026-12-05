#include "MovingHead.h"
#include <DmxSimple.h>

// Globale Variablen einbinden
extern uint8_t gPanTiltColorAdjust[6];             // [0]=PanCenter, [1]=TiltCenter, [2..5]=RGBW-Skalierung
extern uint8_t MovingHeadKanalMasterDimmerValue;   // 8..134

// Audio-Farbmodulation
extern uint8_t gAudioWhiteBoost;   // 0..255 → Weiß anheben
extern uint8_t gAudioColorCut;     // 0..255 → RGB absenken


// ------------------------------------------------------
// Konstruktor
// ------------------------------------------------------
MovingHead::MovingHead(uint16_t address)
  : MovingHeadBase(address),
    r_(0), g_(0), b_(0), w_(0),
    pan_(128), tilt_(128)
{}


// ------------------------------------------------------
// Basisfunktionen
// ------------------------------------------------------
void MovingHead::setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
  r_ = r;
  g_ = g;
  b_ = b;
  w_ = w;
}

void MovingHead::setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) {
  if (color_intensity < 0.0f) color_intensity = 0.0f;
  if (color_intensity > 1.0f) color_intensity = 1.0f;

  uint8_t rs = (uint8_t)(r * color_intensity);
  uint8_t gs = (uint8_t)(g * color_intensity);
  uint8_t bs = (uint8_t)(b * color_intensity);
  uint8_t ws = (uint8_t)(w * color_intensity);

  setColor(rs, gs, bs, ws);
}

void MovingHead::setPan(uint8_t value)  { pan_  = value; }
void MovingHead::setTilt(uint8_t value) { tilt_ = value; }
void MovingHead::setMasterDimmer(uint8_t value) {
  // alter MH nutzt 8..134-Bereich → wir speichern einfach den globalen Wert
  MovingHeadKanalMasterDimmerValue = constrain(value, 8, 134);
}


// ------------------------------------------------------
// DMX-Ausgabe
// ------------------------------------------------------
void MovingHead::writeDMX() {

  // --- Globale Farbskalierung durch Setup-Menü ---
  uint8_t r_adj = (uint8_t)((r_ * gPanTiltColorAdjust[2]) / 255);
  uint8_t g_adj = (uint8_t)((g_ * gPanTiltColorAdjust[3]) / 255);
  uint8_t b_adj = (uint8_t)((b_ * gPanTiltColorAdjust[4]) / 255);
  uint8_t w_adj = (uint8_t)((w_ * gPanTiltColorAdjust[5]) / 255);


  // ------------------------------------------------------
  // AUDIO-FARBE: RGB reduzieren, Weiß boosten
  // ------------------------------------------------------

  // RGB absenken proportional zu gAudioColorCut (0–255)
  uint8_t r_audio = (uint8_t)((uint16_t)r_adj * (255 - gAudioColorCut) / 255);
  uint8_t g_audio = (uint8_t)((uint16_t)g_adj * (255 - gAudioColorCut) / 255);
  uint8_t b_audio = (uint8_t)((uint16_t)b_adj * (255 - gAudioColorCut) / 255);

  // Weiß erhöhen
  uint16_t w_temp = w_adj;
  if (gAudioWhiteBoost > 0) {
    w_temp += ((uint16_t)(255 - w_adj) * gAudioWhiteBoost) / 255;
    if (w_temp > 255) w_temp = 255;
  }
  uint8_t w_audio = (uint8_t)w_temp;


  // ------------------------------------------------------
  // DMX ausgeben (alte MovingHeads: feste Kanäle)
  // ------------------------------------------------------
  DmxSimple.write(addr + 0, pan_);
  DmxSimple.write(addr + 2, tilt_);

  // alter MH: Dimmer-Kanal ist 5 (8..134)
  DmxSimple.write(addr + 5, MovingHeadKanalMasterDimmerValue);

  // RGBW
  DmxSimple.write(addr + 6, r_audio);
  DmxSimple.write(addr + 7, g_audio);
  DmxSimple.write(addr + 8, b_audio);
  DmxSimple.write(addr + 9, w_audio);
}
