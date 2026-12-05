#include "ParDevice.h"
#include <DmxSimple.h>

// --- Globale Farbwerte ---
extern uint8_t gPanTiltColorAdjust[6];     // [2]=R, [3]=G, [4]=B, [5]=W
extern uint8_t ParKanalMasterDimmerValue;  // globaler PAR-Dimmer

// --- Audio-Farbmodulation ---
extern uint8_t gAudioWhiteBoost;   // 0..255 → Weiß hoch
extern uint8_t gAudioColorCut;     // 0..255 → RGB runter

// ------------------------------------------------------------
//                      Konstruktor
// ------------------------------------------------------------
ParDevice::ParDevice(uint8_t startAddr)
    : Device(startAddr), r_(0), g_(0), b_(0), w_(0)
{}

// ------------------------------------------------------------
//                   Farb-Set-Funktionen
// ------------------------------------------------------------
void ParDevice::setColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w) {
    r_ = r;
    g_ = g;
    b_ = b;
    w_ = w;
}

void ParDevice::setColorScaled(uint8_t r, uint8_t g, uint8_t b, uint8_t w, float color_intensity) {
    if (color_intensity < 0.0f) color_intensity = 0.0f;
    if (color_intensity > 1.0f) color_intensity = 1.0f;

    r_ = (uint8_t)(r * color_intensity);
    g_ = (uint8_t)(g * color_intensity);
    b_ = (uint8_t)(b * color_intensity);
    w_ = (uint8_t)(w * color_intensity);
}

// ------------------------------------------------------------
//                      DMX-Ausgabe
// ------------------------------------------------------------
void ParDevice::writeDMX() 
{
    // --- 1) Globale Farbskalierung ---
    uint8_t r_adj = (uint8_t)((r_ * gPanTiltColorAdjust[2]) / 255);
    uint8_t g_adj = (uint8_t)((g_ * gPanTiltColorAdjust[3]) / 255);
    uint8_t b_adj = (uint8_t)((b_ * gPanTiltColorAdjust[4]) / 255);
    uint8_t w_adj = (uint8_t)((w_ * gPanTiltColorAdjust[5]) / 255);

    // --- 2) Audio → Farben modulieren ---
    uint8_t r_audio = (uint8_t)((uint16_t)r_adj * (255 - gAudioColorCut) / 255);
    uint8_t g_audio = (uint8_t)((uint16_t)g_adj * (255 - gAudioColorCut) / 255);
    uint8_t b_audio = (uint8_t)((uint16_t)b_adj * (255 - gAudioColorCut) / 255);

    uint16_t w_temp = w_adj;
    if (gAudioWhiteBoost > 0) {
        w_temp += ((uint16_t)(255 - w_adj) * gAudioWhiteBoost) / 255;
        if (w_temp > 255) w_temp = 255;
    }
    uint8_t w_audio = (uint8_t)w_temp;

    // --- 3) DMX-Kanäle schreiben ---
    DmxSimple.write(addr + 0, ParKanalMasterDimmerValue);  // Dimmer
    DmxSimple.write(addr + 1, r_audio);
    DmxSimple.write(addr + 2, g_audio);
    DmxSimple.write(addr + 3, b_audio);
    DmxSimple.write(addr + 4, w_audio);
}
