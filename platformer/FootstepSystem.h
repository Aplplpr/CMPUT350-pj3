#pragma once

#include <cmath>
#include "Scene.h"
#include "InputComponent.h"
#include "Keyboard.h"
#include "LocationComponent.h"
#include "HealthComponent.h"
#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class FootstepSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("FootstepSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& manager = scene->GetEntityManager();
        auto& inputs = manager.template GetComponentStorage<InputComponent>();
        if (inputs.mOwners.empty()) return kContinue;

        EntityID id = inputs.mOwners.front();
        const auto& input = manager.template GetComponent<InputComponent>(id);
        if (input.keydown[Key::R] && !input.lastKeydown[Key::R]) {
            mStarted = false;
            mDistance = 0.f;
            return kContinue;
        }
        auto position = manager.template GetComponent<LocationComponent>(id).loc;
        float distance = mStarted ? std::hypot(position.x - mPrevious.x, position.y - mPrevious.y) : 0.f;
        mPrevious = position;
        mStarted = true;

        if (manager.template GetComponent<HealthComponent>(id).dead || distance < 0.01f || distance > 8.f) {
            mDistance = 0.f;
            return kContinue;
        }

        mDistance += distance;
        if (mDistance >= 48.f) {
            scene->GetSoundManager().GetSound(mAlternate ? "footstep_2" : "footstep_1").play();
            mAlternate = !mAlternate;
            mDistance -= 48.f;
        }
        return kContinue;
    }

private:
    Point2D mPrevious{};
    bool mStarted = false;
    bool mAlternate = false;
    float mDistance = 0.f;
};

}
