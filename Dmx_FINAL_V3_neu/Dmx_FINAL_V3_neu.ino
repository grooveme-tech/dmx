#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>
#include <DmxSimple.h>

#include "Utils.h"
#include "ButtonHandler.h"
#include "DmxController.h"
#include "EffectEngine.h"
#include "SceneManager.h"

// ---------------- LCD ----------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ---------------- Hardware Pins ----------------
const int JOY_Y_PIN = A0;   // Y-Achse Joystick
const int JOY_X_PIN = A1;   // X-Achse Joystick
const int JOY_BTN = A2;     // Taster im Joystick
const int JOY_CENTER = 512;

const int AUDIO_PIN = A3;
const uint8_t AUDIO_BTN_PIN = 12;
const uint8_t AUDIO_LED_PIN = 13;

// ---------------- Globale Steuerungswerte ----------------
uint8_t ParKanalMasterDimmerValue = 255;
uint8_t MovingHeadKanalMasterDimmerValue = 134;

int audioValue = 160;
bool audioEnabled = true;

uint8_t gAudioWhiteBoost = 0;
uint8_t gAudioColorCut = 0;
float audioEnv = 0.0f;
const float AUDIO_ATTACK = 0.30f;
const float AUDIO_RELEASE = 0.08f;

// Setup-Werte: [0]=PanCenter, [1]=TiltCenter, [2..5]=RGBW-Offset, [6]=AudioSens
uint8_t gPanTiltColorAdjust[7] = { 127, 127, 255, 255, 255, 255, 140 };

const int EEPROM_MAGIC_ADDR = 0;
const uint8_t EEPROM_MAGIC = 0x43;

// ---------------- Globale Objekte ----------------
ButtonHandler buttonHandler;
DmxController dmxController;
EffectEngine effectEngine(&dmxController);
SceneManager sceneManager(&dmxController, &effectEngine);

// ---------------- Szenen-Namen ----------------
const char* SCENE_NAMES[] = { "PAUSE", "INTRO", "SOFT", "GROOVE", "ROCK", "UPSET", "DARK" };

// ---------------- EEPROM Hilfsfunktionen ----------------
void loadSetupFromEEPROM() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) == EEPROM_MAGIC) {
    for (uint8_t i = 0; i < 7; i++) {
      gPanTiltColorAdjust[i] = EEPROM.read(EEPROM_MAGIC_ADDR + 1 + i);
    }
    audioValue = gPanTiltColorAdjust[6];
    Serial.println(F("EEPROM Setup geladen."));
  } else {
    Serial.println(F("Kein EEPROM Setup gefunden -> Standardwerte."));
  }
}

void saveSetupToEEPROM() {
  EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC);
  gPanTiltColorAdjust[6] = (uint8_t)constrain(audioValue, 0, 255);
  for (uint8_t i = 0; i < 7; i++) {
    EEPROM.update(EEPROM_MAGIC_ADDR + 1 + i, gPanTiltColorAdjust[i]);
  }
  Serial.println(F("EEPROM Setup gespeichert."));
}

// ---------------- LCD Anzeige ----------------
static Scene lastShownScene = (Scene)-1;
static uint8_t lastShownVariant = 0;
static int lastShownDim = -1;
static int lastShownAud = -1;
static int lastShownMode = -1;

void updateLcdTopLine(Scene s, uint8_t variant) {
  lcd.setCursor(0, 0);
  lcd.print(F("                "));
  lcd.setCursor(0, 0);
  int idx = (int)s;
  if (idx < 0 || idx > 6) idx = 0;
  lcd.print(SCENE_NAMES[idx]);
  if (s != INTRO) {
    lcd.print(F(" "));
    lcd.print(variant);
  }
}

void updateLcdStatusLine(bool force) {
 int dimPct = map(ParKanalMasterDimmerValue, 0, 255, 0, 100);

  int audDisp = audioEnabled ? map(audioValue, 0, 255, 0, 99) : 0;
  int modDisp = (int)sceneManager.getMoveMode();

  if (force || dimPct != lastShownDim) {
    lastShownDim = dimPct;
    lcd.setCursor(0, 1);
    lcd.print(F("d"));
    if (dimPct < 100) lcd.print(F(" "));
    if (dimPct < 10) lcd.print(F(" "));
    lcd.print(dimPct);
  }

  if (force || audDisp != lastShownAud) {
    lastShownAud = audDisp;
    lcd.setCursor(6, 1);
    if (!audioEnabled) {
      lcd.print(F("aOFF"));
    } else {
      lcd.print(F("a"));
      if (audDisp < 10) lcd.print(F(" "));
      lcd.print(audDisp);
      lcd.print(F(" "));
    }
  }

  if (force || modDisp != lastShownMode) {
    lastShownMode = modDisp;
    lcd.setCursor(12, 1);
    lcd.print(F("m"));
    lcd.print(modDisp);
  }
}

// ---------------- Audio-Taster (nicht-blockierend) ----------------
void handleAudioToggleButton() {
  static bool lastReading = HIGH;
  static bool buttonState = HIGH;
  static unsigned long lastDebounceTime = 0;

  bool reading = digitalRead(AUDIO_BTN_PIN);
  if (reading != lastReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > 35UL) {
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        audioEnabled = !audioEnabled;
        digitalWrite(AUDIO_LED_PIN, audioEnabled ? HIGH : LOW);
        updateLcdStatusLine(true);
        Serial.print(F("Audio -> "));
        Serial.println(audioEnabled ? F("ON") : F("OFF"));
      }
    }
  }
  lastReading = reading;
}

// ---------------- Joystick Setup-Menü (Pan/Tilt & Audio-Sens) ----------------
void runSetupMenu() {
  uint8_t menuItem = 0;  // 0=PanCenter, 1=TiltCenter, 2=AudioSens
  const char* labels[3] = { "Pan Center", "Tilt Center", "Audio Sens" };

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("SETUP (Btn=Next)"));
  delay(600);

  while (digitalRead(JOY_BTN) == LOW) delay(10);

  unsigned long lastAction = millis();
  bool redraw = true;

  while (millis() - lastAction < 8000UL) {
    int joyX = analogRead(JOY_X_PIN);
    int joyY = analogRead(JOY_Y_PIN);

    if (abs(joyX - JOY_CENTER) > 120) {
      lastAction = millis();
      int step = (joyX > JOY_CENTER) ? 2 : -2;
      if (menuItem == 0) gPanTiltColorAdjust[0] = (uint8_t)constrain((int)gPanTiltColorAdjust[0] + step, 0, 255);
      if (menuItem == 1) gPanTiltColorAdjust[1] = (uint8_t)constrain((int)gPanTiltColorAdjust[1] + step, 0, 255);
      if (menuItem == 2) {
        audioValue = constrain(audioValue + step, 0, 255);
        gPanTiltColorAdjust[6] = (uint8_t)audioValue;
      }
      redraw = true;
      delay(40);
    }

    if (abs(joyY - JOY_CENTER) > 250) {
      lastAction = millis();
      menuItem = (menuItem + 1) % 3;
      redraw = true;
      delay(250);
    }

    if (digitalRead(JOY_BTN) == LOW) {
      saveSetupToEEPROM();
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(F("Setup Saved!"));
      delay(700);
      while (digitalRead(JOY_BTN) == LOW) delay(10);
      break;
    }

    if (redraw) {
      redraw = false;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(labels[menuItem]);
      lcd.setCursor(0, 1);
      lcd.print(F("Wert: "));
      if (menuItem == 0) lcd.print(gPanTiltColorAdjust[0]);
      if (menuItem == 1) lcd.print(gPanTiltColorAdjust[1]);
      if (menuItem == 2) lcd.print(audioValue);

      for (uint8_t i = 0; i < dmxController.mhCount; i++) {
        dmxController.mheads[i]->setPan(gPanTiltColorAdjust[0]);
        dmxController.mheads[i]->setTilt(gPanTiltColorAdjust[1]);
        dmxController.mheads[i]->setColor(0, 0, 0, 200);
      }
      dmxController.updateDevices();
    }
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  pinMode(JOY_BTN, INPUT_PULLUP);
  pinMode(AUDIO_BTN_PIN, INPUT_PULLUP);
  pinMode(AUDIO_LED_PIN, OUTPUT);
  digitalWrite(AUDIO_LED_PIN, audioEnabled ? HIGH : LOW);

 

  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("DMX V3 Booting.."));

  loadSetupFromEEPROM();

  buttonHandler.init();
  dmxController.init();
  sceneManager.init();

  // Wenn Joystick-Knopf beim Start gehalten wird -> Setup-Menü öffnen
  if (digitalRead(JOY_BTN) == LOW) {
    runSetupMenu();
  }

  lcd.clear();
  lastShownScene = sceneManager.getCurrentScene();
  lastShownVariant = sceneManager.getSceneVariant();
  updateLcdTopLine(lastShownScene, lastShownVariant);
  updateLcdStatusLine(true);
}

// ---------------- LOOP ----------------
void loop() {
  // 1. Joystick-Dimmer (X-Achse mit Totzone) & Live-Setup-Einstieg
  int joyX = analogRead(JOY_X_PIN);
  int deltaX = joyX - JOY_CENTER;
  static float parSmooth = 255.0f;
  static float mhSmooth = 134.0f;
  static unsigned long lastDimUpdate = 0;

  if (abs(deltaX) > 65 && (millis() - lastDimUpdate > 30UL)) {
    lastDimUpdate = millis();
    float step = (deltaX / 512.0f) * 5.0f;
    parSmooth = constrain(parSmooth + step, 0.0f, 255.0f);
    mhSmooth = map((long)parSmooth, 0, 255, 8, 134);

ParKanalMasterDimmerValue = (uint8_t)parSmooth;
MovingHeadKanalMasterDimmerValue = (uint8_t)mhSmooth;

    updateLcdStatusLine(false);
  }

   // Setup-Menü im Betrieb nur öffnen, wenn Joystick-Knopf ca. 0,8 s gehalten wird
  static unsigned long joyHoldStart = 0;
  if (digitalRead(JOY_BTN) == LOW) {
    if (joyHoldStart == 0) joyHoldStart = millis();
    if (millis() - joyHoldStart > 800UL) {
      joyHoldStart = 0;
      runSetupMenu();
      lcd.clear();
      updateLcdTopLine(sceneManager.getCurrentScene(), sceneManager.getSceneVariant());
      updateLcdStatusLine(true);
    }
  } else {
    joyHoldStart = 0;
  }


  // 2. Audio-Taster & Audio-Hüllkurve (Pin A3)
  handleAudioToggleButton();

  if (!audioEnabled) {
    gAudioWhiteBoost = 0;
    gAudioColorCut = 0;
  } else {
    int rawAudio = analogRead(AUDIO_PIN);
    float level = abs(rawAudio - 512) / 250.0f;
    if (level > audioEnv) audioEnv += (level - audioEnv) * AUDIO_ATTACK;
    else audioEnv += (level - audioEnv) * AUDIO_RELEASE;
    audioEnv = constrain(audioEnv, 0.0f, 1.0f);

    float sensFactor = map(audioValue, 0, 255, 6, 30);
    float base = max(0.0f, audioEnv - 0.015f);
    float strength = constrain(base * sensFactor, 0.0f, 1.0f);

    gAudioWhiteBoost = (uint8_t)(strength * 255.0f);
    gAudioColorCut = gAudioWhiteBoost;
  }

  // 3. Taster, Szenen & Effekte berechnen
  buttonHandler.update();
  sceneManager.update();
  effectEngine.update();

  // 4. LCD bei Szenen-, Stufen- oder Mode-Wechsel aktualisieren
  Scene cur = sceneManager.getCurrentScene();
  uint8_t var = sceneManager.getSceneVariant();
  if (cur != lastShownScene || var != lastShownVariant) {
    lastShownScene = cur;
    lastShownVariant = var;
    updateLcdTopLine(cur, var);
  }
  updateLcdStatusLine(false);

  // 5. Alle berechneten DMX-Werte gebündelt ausgeben
  dmxController.updateDevices();
}
