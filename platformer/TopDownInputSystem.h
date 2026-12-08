#pragma once

#include <cmath>
#include "Scene.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "Keyboard.h"
#include "SystemManager.h"
#include "HealthComponent.h"

namespace ECSEngine {

// Converts keyboard input into top-down movement velocity.
// Position updates and collision responses are handled by other systems.
template <typename... Components>
class TopDownInputSystem : public System<Components...> {
public:
    // Returns the system name. The reference remains valid
    // throughout the lifetime of the program.
    const std::string& GetName() const override {
        static const std::string name("TopDownInputSystem");
        return name;
    }

    // Updates movement velocity for valid entities with input and movement
    // components. Movement is disabled for dead entities.
    // The scene owns all accessed components and must remain valid during
    // this call. No component references are retained between frames.
    // Returns kContinue to allow subsequent systems to run.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {
        auto& manager = scene->GetEntityManager();
        auto& inputs = manager.template GetComponentStorage<InputComponent>();

        for (size_t i = 0; i < inputs.mStorage.size(); i++) {
            EntityID id = inputs.mOwners[i];

            if (!manager.IsValidEntity(id)) continue;
            if (!manager.template HasComponent<MovementComponent>(id)) continue;

            const auto& input = inputs.mStorage[i];
            auto& movement = manager.template GetComponent<MovementComponent>(id);

            // Disable movement when the player is dead.
            if (manager.template HasComponent<HealthComponent>(id)) {
                const auto& health =
                    manager.template GetComponent<HealthComponent>(id);

                if (health.dead || health.health <= 0) {
                    movement.velocity = Point2D(0.0f, 0.0f);
                    continue;
                }
            }

            float x = 0.f;
            float y = 0.f;

            if (input.keydown[Key::A]) x -= 1.f;
            if (input.keydown[Key::D]) x += 1.f;
            if (input.keydown[Key::W]) y -= 1.f;
            if (input.keydown[Key::S]) y += 1.f;

            // Normalize diagonal movement so that moving diagonally
            // does not increase the player's total movement speed.
            float length = std::sqrt(x * x + y * y);

            if (length > 0.f) {
                x /= length;
                y /= length;
            }

            movement.velocity.x = x * mMoveSpeed;
            movement.velocity.y = y * mMoveSpeed;
        }

        return kContinue;
    }

private:
    // Movement speed in world units per second.
    float mMoveSpeed = 240.f;
};

}  // namespace ECSEngine