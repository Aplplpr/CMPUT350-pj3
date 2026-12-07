#pragma once

#include "EntityManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include "SpriteManager.h"
#include "SoundManager.h"
#include "ShaderManager.h"
#include "ParticleEmitter.h"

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
  virtual ShaderManager& GetShaderManager() = 0;
  virtual ParticleEmitter& GetParticleEmitter() = 0;
};
}
