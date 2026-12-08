#pragma once

#include <cmath>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "InputComponent.h"
#include "EnemyComponent.h"
#include "HealthComponent.h"

namespace ECSEngine {

// Controls enemy movement using distance-based player detection.
// Position updates and collision responses are handled by other systems.
template <typename... Components>
class EnemySystem : public System<Components...> {
public:
    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("EnemySystem");
        return name;
    }

    // Updates enemy velocities based on the player's position.
    // Assumes the first entity with InputComponent is the player.
    // The player requires HealthComponent and LocationComponent.
    // Each enemy requires health, location, and movement components.
    // All component references belong to the current scene and are
    // not retained between frames.
    // Returns kContinue after processing all enemies.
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

            // Reset velocity before checking whether chasing is allowed.
            movement.velocity = Point2D(0.0f, 0.0f);

            if (health.dead || playerHealth.dead) {
                continue;
            }

            // Calculate the displacement and distance to the player
            // in world coordinates.
            float dx = playerLocation.loc.x - location.loc.x;
            float dy = playerLocation.loc.y - location.loc.y;

            float distance = std::sqrt(dx * dx + dy * dy);

            // Chase only within detection range.
            // The minimum distance prevents division by zero.
            if (distance > 0.01f &&
                distance <= enemy.detectionRange) {

                // Normalize the direction vector to maintain a constant
                // movement speed regardless of distance or direction.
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