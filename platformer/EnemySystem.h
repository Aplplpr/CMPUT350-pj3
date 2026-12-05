#pragma once

#include <cmath>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "InputComponent.h"
#include "EnemyComponent.h"
#include "HealthComponent.h"

namespace ECSEngine {

template <typename... Components>
class EnemySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("EnemySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        if (inputs.mOwners.empty()) {
            return kContinue;
        }

        EntityID playerID = inputs.mOwners[0];

        const auto& playerHealth =
            manager.template GetComponent<HealthComponent>(playerID);

        const auto& playerLocation =
            manager.template GetComponent<LocationComponent>(playerID);

        auto& enemies =
            manager.template GetComponentStorage<EnemyComponent>();

        for (size_t i = 0; i < enemies.mStorage.size(); i++) {
            EntityID id = enemies.mOwners[i];

            const auto& enemy = enemies.mStorage[i];

            const auto& health =
                manager.template GetComponent<HealthComponent>(id);

            const auto& location =
                manager.template GetComponent<LocationComponent>(id);

            auto& movement =
                manager.template GetComponent<MovementComponent>(id);

            // Stop dead enemies or enemies without a living target.
            movement.velocity = Point2D(0.0f, 0.0f);

            if (health.dead || playerHealth.dead) {
                continue;
            }

            float dx = playerLocation.loc.x - location.loc.x;
            float dy = playerLocation.loc.y - location.loc.y;

            float distance = std::sqrt(dx * dx + dy * dy);

            // Chase the player only within detection range.
            if (distance > 0.01f &&
                distance <= enemy.detectionRange) {

                movement.velocity.x =
                    dx / distance * enemy.moveSpeed;

                movement.velocity.y =
                    dy / distance * enemy.moveSpeed;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine