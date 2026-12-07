#pragma once

#include "SceneView.h"
#include "SceneEffects.h"
#include "ParallaxLayers.h"
#include "ParticleSystem.h"

namespace ECSEngine {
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
    bool effects = mEffects.BeginFrame(mEntityManager, mWindowManager, mShaderManager, mParticleEmitter);
    tSystemReturn result = mSystemManager.Run(engine, this, [&](const std::string& name) {
      if (effects && mEffects.AfterSystem(name, mEntityManager, mParticleEmitter)) {
        mParticles.Clear();
        mParticleEmitter.Clear();
      }
    });
    if (effects) {
      mParallax.Draw(mWindowManager);
      mParticles.Run(engine, this);
    }
    return result == kExit ? kSceneDone : kSceneContinue;
  }
  SpriteManager& GetSpriteManager() override {
    return mSpriteManager;
  }

  SoundManager& GetSoundManager() override {
    return mSoundManager;
  }

  ShaderManager& GetShaderManager() override {
    return mShaderManager;
  }

  ParticleEmitter& GetParticleEmitter() override {
    return mParticleEmitter;
  }
private:
  EntityManager<Components...> mEntityManager;
  SystemManager<Components...> mSystemManager;
  WindowManager mWindowManager;
  SpriteManager mSpriteManager;
  SoundManager mSoundManager;
  ShaderManager mShaderManager;
  ParticleEmitter mParticleEmitter;
  SceneEffects<Components...> mEffects;
  ParallaxLayers mParallax;
  ParticleSystem<Components...> mParticles;
};

}