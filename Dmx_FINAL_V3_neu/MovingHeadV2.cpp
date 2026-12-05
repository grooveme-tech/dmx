#include "MovingHeadV2.h"
#include <DmxSimple.h>

// --- Globale Variablen einbinden ---
extern uint8_t gPanTiltColorAdjust[6];       // [0]=PAN-Center, [1]=TILT-Center, [2..5]=RGBW
extern uint8_t MovingHeadKanalMasterDimmerValue;  // globaler Dimmer 8..134 Bereich

// --- Audio-Farbmodulation ---
extern uint8_t gAudioWhiteBoost;   // 0..255 (weiß hoch)
extern uint8_t gAudioColorCut;     // 0..255 (rgb runter)

// ------------------------------------------------------
//      MovingHeadV2 – für Geräte mit 0–255 Dimmer
// ------------------------------------------------------

MovingHeadV2::MovingHeadV2(uint16_t address)
  : MovingHeadBase(address),
    r_(0), g_(0), b_(0), w_(0),
    pan_(128), tilt_(128), masterDimmer_(255)
{}

// --- Grundfunktionen für Farben & Bewegung ---
void MovingHeadV2::setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
  r_ = r; g_ = g; b_ = b; w_ = w;
}

void MovingHeadV2::setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) {
  if (color_intensity < 0.0f) color_intensity = 0.0f;
  if (color_intensity > 1.0f) color_intensity = 1.0f;
  uint8_t rs = (uint8_t)(r * color_intensity);
  uint8_t gs = (uint8_t)(g * color_intensity);
  uint8_t bs = (uint8_t)(b * color_intensity);
  uint8_t ws = (uint8_t)(w * color_intensity);
  setColor(rs, gs, bs, ws);
}

void MovingHeadV2::setPan(uint8_t value)  { pan_  = value; }
void MovingHeadV2::setTilt(uint8_t value) { tilt_ = value; }

void MovingHeadV2::setMasterDimmer(uint8_t value) {
  masterDimmer_ = constrain(value, 0, 255);
}

// ------------------------------------------------------
//                   DMX-Ausgabe
// ------------------------------------------------------
void MovingHeadV2::writeDMX() {
  // --- Bewegungsdämpfung relativ zum gespeicherten Mittelpunkt ---
  const float PAN_SCALE  = 0.25f;   // 25% vom möglichen Ausschlag
  const float TILT_SCALE = 0.25f;

  int panCenter  = gPanTiltColorAdjust[0];
  int tiltCenter = gPanTiltColorAdjust[1];

  int panOffset  = int(pan_)  - panCenter;
  int tiltOffset = int(tilt_) - tiltCenter;

  int pan_scaled  = constrain(panCenter  + int(panOffset  * PAN_SCALE),  0, 255);
  int tilt_scaled = constrain(tiltCenter + int(tiltOffset * TILT_SCALE), 0, 255);

  // --- Farben global skalieren (Setup-Menu) ---
  uint8_t r_adj = (uint8_t)((r_ * gPanTiltColorAdjust[2]) / 255);
  uint8_t g_adj = (uint8_t)((g_ * gPanTiltColorAdjust[3]) / 255);
  uint8_t b_adj = (uint8_t)((b_ * gPanTiltColorAdjust[4]) / 255);
  uint8_t w_adj = (uint8_t)((w_ * gPanTiltColorAdjust[5]) / 255);

  // ------------------------------------------------------
  //                AUDIO-FARBE anwenden
  //  -> Weiß erhöhen
  //  -> RGB absenken
  // ------------------------------------------------------

  // RGB absenken:
  uint8_t r_audio = (uint8_t)((uint16_t)r_adj * (255 - gAudioColorCut) / 255);
  uint8_t g_audio = (uint8_t)((uint16_t)g_adj * (255 - gAudioColorCut) / 255);
  uint8_t b_audio = (uint8_t)((uint16_t)b_adj * (255 - gAudioColorCut) / 255);

  // Weiß erhöhen:
  uint16_t w_temp = w_adj;
  if (gAudioWhiteBoost > 0) {
    w_temp += ((uint16_t)(255 - w_adj) * gAudioWhiteBoost) / 255;
    if (w_temp > 255) w_temp = 255;
  }
  uint8_t w_audio = (uint8_t)w_temp;

  // ------------------------------------------------------
  //                   DMX ausgeben
  // ------------------------------------------------------

  // Dimmer 8..134 global → skaliert auf 0..255 (0–255 Gerätedimmer)
  uint8_t scaledDimmer = map(MovingHeadKanalMasterDimmerValue, 8, 134, 0, 255);

  DmxSimple.write(addr + 0, pan_scaled);
  DmxSimple.write(addr + 2, tilt_scaled);
  DmxSimple.write(addr + 5, scaledDimmer);
  DmxSimple.write(addr + 7, r_audio);
  DmxSimple.write(addr + 8, g_audio);
  DmxSimple.write(addr + 9, b_audio);
  DmxSimple.write(addr + 10, w_audio);


}
