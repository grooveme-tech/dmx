#pragma once
#include "Utils.h"
#include "DmxController.h"
#include "EffectEngine.h"

enum Scene {
  PAUSE = 0,
  INTRO,
  SOFT,
  GROOVE,
  ROCK,
  UPSET,
  DARK
};

class SceneManager {
public:
  SceneManager(DmxController* ctrl, EffectEngine* eff);
  void init();
  void update();

  Scene getCurrentScene() const { return currentScene; }
  Movement getMoveMode() const { return moveMode; }
  uint8_t getSceneVariant() const { return sceneVariant; }

private:
  void applySceneEffect();
  void applySceneVisuals(Scene scene, float intensity);

  DmxController* controller;
  EffectEngine* effects;

  Scene currentScene;
  Scene previousScene;
  Movement moveMode;
  uint8_t sceneVariant;
};
