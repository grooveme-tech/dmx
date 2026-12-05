#include <Arduino.h>
#include "SceneManager.h"
#include "ButtonHandler.h"
#include "ParDevice.h"
#include "MovingHead.h"
#include "MovingHeadV2.h"
#include "EffectEngine.h"
#include "Utils.h"

extern uint8_t gPanTiltColorAdjust[];
extern ButtonHandler buttonHandler;

static unsigned long pauseStart = 0;
static bool pauseFirst = true;

static unsigned long introStart = 0;
static bool introFirst = true;

static unsigned long softStart = 0;
static bool softFirst = true;

static unsigned long grooveStart = 0;
static bool grooveFirst = true;

static unsigned long rockStart = 0;
static bool rockFirst = true;

static unsigned long upsetFadeStart = 0;
static bool upsetFadeFirst = true;

static unsigned long darkStart = 0;
static bool darkFirst = true;

SceneManager::SceneManager(DmxController* ctrl, EffectEngine* eff) {
  controller = ctrl;
  effects = eff;
  currentScene = PAUSE;
  previousScene = PAUSE;
  moveMode = NONE;
  sceneVariant = 1;
}

void SceneManager::init() {
  controller->addParDevice(new ParDevice(PAR1_ADDR));
  controller->addParDevice(new ParDevice(PAR2_ADDR));
  controller->addParDevice(new ParDevice(PAR3_ADDR));
  controller->addParDevice(new ParDevice(PAR4_ADDR));

 
  controller->addMovingHead(new MovingHead(MH1_ADDR));
  controller->addMovingHead(new MovingHead(MH2_ADDR));
  controller->addMovingHead(new MovingHeadV2(MH3_ADDR));
  controller->addMovingHead(new MovingHeadV2(MH4_ADDR));


  Serial.println(F("SceneManager V3 (4 PARs + 4 MHs) initialisiert."));
}

void SceneManager::update() {
  bool moveBtnPressed = buttonHandler.wasPressed(0);

  Scene requestedScene = currentScene;
  bool sceneBtnPressed = false;

  if (buttonHandler.wasPressed(1)) { requestedScene = PAUSE;  sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(2)) { requestedScene = INTRO;  sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(3)) { requestedScene = SOFT;   sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(4)) { requestedScene = GROOVE; sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(5)) { requestedScene = ROCK;   sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(6)) { requestedScene = UPSET;  sceneBtnPressed = true; }
  if (buttonHandler.wasPressed(7)) { requestedScene = DARK;   sceneBtnPressed = true; }

  if (sceneBtnPressed) {
    if (requestedScene == currentScene) {
      uint8_t maxVariants = (currentScene == UPSET) ? 3 : ((currentScene == INTRO) ? 1 : 2);
      sceneVariant = (sceneVariant % maxVariants) + 1;

      if (sceneVariant == 1) {
        effects->applyEffect(EFFECT_NONE);
      } else if (sceneVariant == 2) {
        switch (currentScene) {
          case PAUSE:  effects->applyEffect(COLOR_FADE);  break;
          case SOFT:   effects->applyEffect(DIMMER_FADE); break;
          case GROOVE: effects->applyEffect(COLOR_CHASE); break;
          case ROCK:   effects->applyEffect(RAINBOW);     break;
          case UPSET:  effects->applyEffect(COLOR_CHASE); break;
          default:     effects->applyEffect(EFFECT_NONE); break;
        }
      } else {
        effects->applyEffect(EFFECT_NONE);
      }

      Serial.print(F("Szene-Stufe -> "));
      Serial.println(sceneVariant);
    } else {
      currentScene = requestedScene;
      sceneVariant = 1;
      effects->applyEffect(EFFECT_NONE);
    }
  }

  if (currentScene != previousScene) {
    if (currentScene == PAUSE)  pauseFirst = true;
    if (currentScene == INTRO)  introFirst = true;
    if (currentScene == SOFT)   softFirst = (previousScene != INTRO);
    if (currentScene == GROOVE) grooveFirst = (previousScene == PAUSE);
    if (currentScene == ROCK)   rockFirst = (previousScene == PAUSE);
    if (currentScene == UPSET)  upsetFadeFirst = true;
    if (currentScene == DARK)   darkFirst = true;

    if (!moveBtnPressed) {
      moveMode = NONE;
      effects->setMovement(moveMode);
    }

    uint8_t safePan = (uint8_t)constrain((int)gPanTiltColorAdjust[0], 0, 255);
    uint8_t safeTilt = (uint8_t)constrain((int)gPanTiltColorAdjust[1], 0, 255);
    for (uint8_t i = 0; i < controller->mhCount; i++) {
      controller->mheads[i]->setPan(safePan);
      controller->mheads[i]->setTilt(safeTilt);
    }

    Serial.print(F("Szene gewechselt -> "));
    Serial.println((int)currentScene);
    previousScene = currentScene;
  }

  if (moveBtnPressed) {
    moveMode = (Movement)((moveMode + 1) % 4);
    effects->setMovement(moveMode);
    Serial.print(F("MoveMode = "));
    Serial.println((int)moveMode);
  }

  applySceneEffect();
}

void SceneManager::applySceneEffect() {
  applySceneVisuals(currentScene, 1.0f);
}

void SceneManager::applySceneVisuals(Scene scene, float intensity) {
  unsigned long t = millis();
  float panBase = (float)gPanTiltColorAdjust[0];
  float tiltBase = (float)gPanTiltColorAdjust[1];

  switch (scene) {

    case PAUSE: {
      if (pauseFirst) {
        pauseFirst = false;
        pauseStart = millis();
        uint8_t safePan = (uint8_t)constrain((int)panBase, 0, 255);
        uint8_t safeTilt = (uint8_t)constrain((int)tiltBase, 0, 255);
        for (uint8_t i = 0; i < controller->mhCount; i++) {
          controller->mheads[i]->setPan(safePan);
          controller->mheads[i]->setTilt(safeTilt);
        }
      }

      unsigned long elapsed = millis() - pauseStart;
      float fadeFactor = (elapsed < 6000UL) ? ((float)elapsed / 6000.0f) * 0.5f : 0.5f;

      for (uint8_t i = 0; i < controller->parCount; i++) {
        float ph = (t / 15000.0f) + i * 0.33f;
        uint8_t r = (uint8_t)((sin(ph * TWO_PI) * 0.5f + 0.5f) * 115 * 0.9f * intensity * fadeFactor);
        uint8_t g = (uint8_t)((sin(ph * TWO_PI + 2.094f) * 0.5f + 0.5f) * 115 * 0.9f * intensity * fadeFactor);
        uint8_t b = (uint8_t)((sin(ph * TWO_PI + 4.188f) * 0.5f + 0.5f) * 115 * 0.9f * intensity * fadeFactor);
        controller->pars[i]->setColor(r, g, b, 0);
      }

      float mhPhase = fmod((t / 20000.0f), 0.5f);
      float blend = (sin(mhPhase * TWO_PI) * 0.5f + 0.5f);
      uint8_t r1 = (uint8_t)(255 * blend);
      uint8_t g1 = (uint8_t)(255 * (1.0f - blend));
      uint8_t w1 = 200;

      for (uint8_t i = 0; i < controller->mhCount; i++) {
        controller->mheads[i]->setColor(
          (uint8_t)(r1 * fadeFactor),
          (uint8_t)(g1 * fadeFactor),
          0,
          (uint8_t)(w1 * fadeFactor));
      }
      break;
    }

    case INTRO: {
      if (introFirst) {
        introFirst = false;
        introStart = millis();
      }

      unsigned long elapsed = millis() - introStart;
      float k = (elapsed < 60000UL) ? (float)elapsed / 60000.0f : 1.0f;

      for (uint8_t i = 0; i < controller->parCount; i++) {
        float ph = (t / 10000.0f) + i * 0.25f;
        uint8_t r = (uint8_t)((180 + 60 * sin(ph * TWO_PI)) * k);
        uint8_t g = (uint8_t)((40 + 20 * sin(ph * TWO_PI + 1.0f)) * k);
        uint8_t b = 0;

        if (elapsed > 45000UL) {
          float blend = (float)(elapsed - 45000UL) / 15000.0f;
          r = (uint8_t)(r * (1.0f - blend) + 255 * blend);
          g = (uint8_t)(g * (1.0f - blend) + 100 * blend);
          b = (uint8_t)(b * (1.0f - blend) + 80 * blend);
        }
        controller->pars[i]->setColor(r, g, b, 0);
      }

      if (moveMode == NONE) {
        const float PAN_RADIUS = 25.0f;
        const float TILT_RADIUS = 15.0f;
        const float CYCLE_TIME = 20000.0f;

        for (uint8_t i = 0; i < controller->mhCount; i++) {
          float ph = (t / 20000.0f) + i * 0.5f;
          uint8_t r = (uint8_t)((180 + 40 * sin(ph * TWO_PI)) * k);
          uint8_t g = (uint8_t)((80 + 30 * sin(ph * TWO_PI + 1.57f)) * k);
          uint8_t w = (uint8_t)(255 * k);
          controller->mheads[i]->setColor(r, g, 0, w);

          float pan = panBase + PAN_RADIUS * sin((t / CYCLE_TIME) * TWO_PI + i * 0.5f);
          float tilt = tiltBase + TILT_RADIUS * cos((t / CYCLE_TIME) * TWO_PI + i * 0.5f);
          controller->mheads[i]->setPan((uint8_t)constrain(pan, 0.0f, 255.0f));
          controller->mheads[i]->setTilt((uint8_t)constrain(tilt, 0.0f, 255.0f));
        }
      }

      if (elapsed >= 60000UL) {
        currentScene = SOFT;
        sceneVariant = 1;
        introFirst = true;
        Serial.println(F("Scene INTRO finished -> switching to SOFT"));
      }
      break;
    }

    case SOFT: {
      if (softFirst) {
        softFirst = false;
        softStart = millis();
      }

      unsigned long elapsed = millis() - softStart;
      float fadeFactor = (elapsed < 6000UL) ? (float)elapsed / 6000.0f : 1.0f;

      for (uint8_t i = 0; i < controller->parCount; i++) {
        float wave = sin((t / 4000.0f) * TWO_PI - i * 1.2f) * 0.5f + 0.5f;
        float sharp = wave * wave;
        uint8_t r = (uint8_t)(255 * sharp * fadeFactor);
        uint8_t g = (uint8_t)(130 * sharp * fadeFactor);
        uint8_t b = (uint8_t)(210 * (1.0f - sharp * 0.5f) * fadeFactor);
        controller->pars[i]->setColor(r, g, b, 0);
      }

      if (moveMode == NONE) {
        float ph = (t / 12000.0f);
        uint8_t r = (uint8_t)((160 + 95 * (sin(ph * TWO_PI) * 0.5f + 0.5f)) * fadeFactor);
        uint8_t g = (uint8_t)((110 + 90 * (sin(ph * TWO_PI + 1.047f) * 0.5f + 0.5f)) * fadeFactor);
        uint8_t b = (uint8_t)((180 + 75 * (sin(ph * TWO_PI + 2.094f) * 0.5f + 0.5f)) * fadeFactor);

        for (uint8_t i = 0; i < controller->mhCount; i++) {
          controller->mheads[i]->setColor(r, g, b, 0);
          float dir = (i % 2 == 0) ? 1.0f : -1.0f;
          float pan = panBase + dir * 35.0f * sin((t / 11000.0f) * TWO_PI);
          float tilt = tiltBase + 15.0f * sin((t / 5500.0f) * TWO_PI + i * 0.6f);
          controller->mheads[i]->setPan((uint8_t)constrain(pan, 0.0f, 255.0f));
          controller->mheads[i]->setTilt((uint8_t)constrain(tilt, 0.0f, 255.0f));
        }
      }
      break;
    }
    case GROOVE: {
      if (grooveFirst) {
        grooveFirst = false;
        grooveStart = millis();
      }
      unsigned long elapsed = millis() - grooveStart;
      float fadeFactor = (elapsed < 6000UL) ? (float)elapsed / 6000.0f : 1.0f;

      for (uint8_t i = 0; i < controller->parCount; i++) {
        float pulse = sin((t / 1800.0f) * TWO_PI - i * 1.1f) * 0.5f + 0.5f;
        float beam = pulse * pulse * pulse * pulse;
        uint8_t r = (uint8_t)((40 + 215 * beam) * fadeFactor);
        uint8_t g = (uint8_t)((15 + 110 * beam) * fadeFactor);
        uint8_t b = (uint8_t)((120 * (1.0f - beam) + 40 * beam) * fadeFactor);
        controller->pars[i]->setColor(r, g, b, 0);
      }

      if (moveMode == NONE) {
        float tiltShift = ((t / 3000UL) % 2 == 0) ? 12.0f : -12.0f;
        for (uint8_t i = 0; i < controller->mhCount; i++) {
          float colorPhase = (t / 6000.0f) + i * 0.5f;
          uint8_t r = (uint8_t)(210 + 45 * sin(colorPhase * TWO_PI));
          uint8_t g = (uint8_t)(100 + 50 * sin(colorPhase * TWO_PI + 1.2f));
          uint8_t b = (uint8_t)(90 + 40 * sin(colorPhase * TWO_PI + 2.1f));
          controller->mheads[i]->setColor(
            (uint8_t)(r * fadeFactor),
            (uint8_t)(g * fadeFactor),
            (uint8_t)(b * fadeFactor),
            (uint8_t)(60 * fadeFactor));

          float dir = (i % 2 == 0) ? 1.0f : -1.0f;
          float pan = panBase + dir * 48.0f * sin((t / 4500.0f) * TWO_PI);
          float tilt = tiltBase + tiltShift + 18.0f * sin((t / 2250.0f) * TWO_PI + i);
          controller->mheads[i]->setPan((uint8_t)constrain(pan, 0.0f, 255.0f));
          controller->mheads[i]->setTilt((uint8_t)constrain(tilt, 0.0f, 255.0f));
        }
      }
      break;
    }

    case ROCK: {
      if (rockFirst) {
        rockFirst = false;
        rockStart = millis();
      }
      unsigned long elapsed = millis() - rockStart;
      float fadeFactor = (elapsed < 6000UL) ? (float)elapsed / 6000.0f : 1.0f;

      uint8_t blinderPar = (t / 1200UL) % (controller->parCount > 0 ? controller->parCount : 1);
      bool blinderFlash = ((t % 1200UL) < 70UL);

      for (uint8_t i = 0; i < controller->parCount; i++) {
        if (blinderFlash && i == blinderPar) {
          controller->pars[i]->setColor(
            (uint8_t)(255 * fadeFactor),
            (uint8_t)(255 * fadeFactor),
            (uint8_t)(255 * fadeFactor),
            (uint8_t)(255 * fadeFactor));
        } else {
          float pulse = sin((t / 900.0f) * TWO_PI - i * 1.3f) * 0.5f + 0.5f;
          float beam = pulse * pulse * pulse;
          uint8_t r = (uint8_t)(255 * beam * fadeFactor);
          uint8_t b = (uint8_t)(220 * (1.0f - beam) * fadeFactor);
          controller->pars[i]->setColor(r, 0, b, 0);
        }
      }

      if (moveMode == NONE) {
        for (uint8_t i = 0; i < controller->mhCount; i++) {
          float colorPhase = (t / 2000.0f) + i * 0.7f;
          uint8_t r = (uint8_t)(90 + 165 * (sin(colorPhase * TWO_PI) * 0.5f + 0.5f));
          uint8_t g = 20;
          uint8_t b = (uint8_t)(180 + 75 * (cos(colorPhase * TWO_PI) * 0.5f + 0.5f));
          uint8_t w = (uint8_t)(200 * fabs(sin(colorPhase * TWO_PI)));
          controller->mheads[i]->setColor(
            (uint8_t)(r * fadeFactor),
            (uint8_t)(g * fadeFactor),
            (uint8_t)(b * fadeFactor),
            (uint8_t)(w * fadeFactor));

          float dir = (i % 2 == 0) ? 1.0f : -1.0f;
          float pan = panBase + dir * 65.0f * sin((t / 2600.0f) * TWO_PI + i * 0.5f);
          float tilt = tiltBase + 30.0f * sin((t / 1300.0f) * TWO_PI + i);
          controller->mheads[i]->setPan((uint8_t)constrain(pan, 0.0f, 255.0f));
          controller->mheads[i]->setTilt((uint8_t)constrain(tilt, 0.0f, 255.0f));
        }
      }
      break;
    }

    case UPSET: {
      static unsigned long lastTargetUpdate = 0;
      static float targetPan[4] = { 127.0f, 127.0f, 127.0f, 127.0f };
      static float targetTilt[4] = { 127.0f, 127.0f, 127.0f, 127.0f };

      if (upsetFadeFirst) {
        upsetFadeFirst = false;
        upsetFadeStart = millis();
        lastTargetUpdate = 0;
        Serial.println(F("Szene UPSET gestartet"));
      }
      unsigned long elapsed = millis() - upsetFadeStart;
      float fadeFactor = (elapsed < 6000UL) ? (float)elapsed / 6000.0f : 1.0f;
      unsigned long now = millis();

      if (sceneVariant == 1) {
        const uint8_t chaseColors[4][3] = {
          { 255, 0, 0 },
          { 255, 255, 255 },
          { 0, 80, 255 },
          { 255, 180, 0 }
        };
        uint8_t chaseStep = (now / 180) % 4;
        for (uint8_t i = 0; i < controller->parCount; i++) {
          uint8_t colorIdx = (i + chaseStep) % 4;
          controller->pars[i]->setColor(
            (uint8_t)(chaseColors[colorIdx][0] * fadeFactor),
            (uint8_t)(chaseColors[colorIdx][1] * fadeFactor),
            (uint8_t)(chaseColors[colorIdx][2] * fadeFactor),
            (colorIdx == 1) ? (uint8_t)(255 * fadeFactor) : 0);
        }
      } else if (sceneVariant == 3) {
        bool strobeOn = ((now / 65UL) % 2 == 0);
        for (uint8_t i = 0; i < controller->parCount; i++) {
          if (strobeOn) {
            controller->pars[i]->setColor(255, (i % 2 == 0) ? 255 : 0, (i % 2 == 0) ? 255 : 0, 255);
          } else {
            controller->pars[i]->setColor(0, 0, 0, 0);
          }
        }
      }

      if (moveMode == NONE) {
        unsigned long jumpInterval = (sceneVariant == 1) ? 450UL : ((sceneVariant == 2) ? 220UL : 150UL);
        int minAmp = (sceneVariant == 1) ? 35 : ((sceneVariant == 2) ? 55 : 75);
        int maxAmp = (sceneVariant == 1) ? 75 : ((sceneVariant == 2) ? 95 : 115);

        if (now - lastTargetUpdate >= jumpInterval) {
          lastTargetUpdate = now;
          for (uint8_t i = 0; i < controller->mhCount && i < 4; i++) {
            float dir = (i % 2 == 0) ? 1.0f : -1.0f;
            targetPan[i] = panBase + dir * random(minAmp, maxAmp) * ((random(0, 2) == 0) ? 1.0f : -1.0f);
            targetTilt[i] = tiltBase + random(-45, 45);
          }
        }

        for (uint8_t i = 0; i < controller->mhCount && i < 4; i++) {
          controller->mheads[i]->setPan((uint8_t)constrain(targetPan[i], 0.0f, 255.0f));
          controller->mheads[i]->setTilt((uint8_t)constrain(targetTilt[i], 0.0f, 255.0f));

          uint8_t r = ((now / 150UL + i) % 2 == 0) ? 255 : 40;
          uint8_t b = ((now / 150UL + i) % 2 == 0) ? 40 : 255;
          uint8_t w = (sceneVariant == 3 || (now / 300UL) % 3 == 0) ? 255 : 0;
          controller->mheads[i]->setColor(
            (uint8_t)(r * fadeFactor),
            0,
            (uint8_t)(b * fadeFactor),
            (uint8_t)(w * fadeFactor));
        }
      }

      if (elapsed >= 30000UL) {
        currentScene = ROCK;
        sceneVariant = 1;
        effects->applyEffect(EFFECT_NONE);
        upsetFadeFirst = true;
        Serial.println(F("Szene UPSET beendet -> Wechsel zu ROCK"));
      }
      break;
    }

    case DARK: {
      if (darkFirst) {
        darkFirst = false;
        darkStart = millis();
      }

      unsigned long elapsed = millis() - darkStart;
      if (elapsed <= 1000UL) {
        float k = 1.0f - (float)elapsed / 2000.0f;
        for (uint8_t i = 0; i < controller->parCount; i++) {
          controller->pars[i]->setColorScaled(5, 5, 0, 0, k);
        }
        for (uint8_t i = 0; i < controller->mhCount; i++) {
          controller->mheads[i]->setColorScaled(0, 10, 0, 0, k);
        }
      } else if (elapsed <= 6000UL) {
        for (uint8_t i = 0; i < controller->parCount; i++) {
          controller->pars[i]->setColor(5, 5, 0, 0);
        }
        for (uint8_t i = 0; i < controller->mhCount; i++) {
          controller->mheads[i]->setColor(0, 10, 0, 0);
        }
      } else if (sceneVariant == 1) {
        currentScene = PAUSE;
        darkFirst = true;
        Serial.println(F("Scene DARK finished -> switching to PAUSE"));
      }
      break;
    }
  }
}
