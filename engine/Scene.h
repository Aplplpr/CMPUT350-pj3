#pragma once

#include "EntityManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "SpriteManager.h"
#include "SoundManager.h"
namespace ECSEngine {
template <typename... Components>
class EngineView;

enum tSceneReturn {
  kSceneContinue,
  kSceneDone
};

template <typename... Components>
class SceneView {
public:
  virtual ~SceneView() = default;
  virtual EntityManager<Components...>& GetEntityManager() = 0;
  virtual WindowManager& GetWindowManager() = 0;
  virtual SystemManager<Components...>& GetSystemManager() = 0;
  virtual tSceneReturn DoOneFrame( EngineView<Components...>* engine) = 0;
  virtual SpriteManager& GetSpriteManager() = 0;
  virtual SoundManager& GetSoundManager() = 0;
};
template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
  explicit ECSScene(const WindowManager& windowManager): mWindowManager(windowManager) {}

  EntityManager<Components...>& GetEntityManager() override { 
    return mEntityManager;
  }

  WindowManager& GetWindowManager() override {
    return mWindowManager;
  }

  SystemManager<Components...>& GetSystemManager() override {
    return mSystemManager;
  }

  tSceneReturn DoOneFrame(EngineView<Components...>* engine) override {
    if (mSystemManager.Run(engine, this) == kExit) {
      return kSceneDone;
    }
    return kSceneContinue;
  }
  SpriteManager& GetSpriteManager() override {
    return mSpriteManager;
  }

  SoundManager& GetSoundManager() override {
    return mSoundManager;
  }
private:
  EntityManager<Components...> mEntityManager;
  SystemManager<Components...> mSystemManager;
  WindowManager mWindowManager;
  SpriteManager mSpriteManager;
  SoundManager mSoundManager;
};

}