#pragma once

#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "InputComponent.h"
#include "HealthComponent.h"
#include "EnemyComponent.h"

namespace ECSEngine {

// Handles damage caused by contact between players and enemies.
// Uses temporary invincibility to prevent continuous damage every frame.
template <typename... Components>
class ContactDamageSystem : public System<Components...> {
public:
    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("ContactDamageSystem");
        return name;
    }

    // Checks contact between living players and enemies using world-space
    // collision bounds. Both require health, location, and collision components.
    // Updates player health and invincibility duration when damage occurs.
    // The scene owns all accessed components and sound resources.
    // No resource references are retained between frames.
    // Returns kContinue after processing all players.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        auto& enemies =
            manager.template GetComponentStorage<EnemyComponent>();

        for (EntityID playerID : inputs.mOwners) {
            auto& health =
                manager.template GetComponent<HealthComponent>(playerID);

            if (health.dead || health.health <= 0) continue;

            // Skip damage detection during the invincibility period.
            // The cooldown is measured in frames.
            if (health.invincibleFrames > 0) {
                health.invincibleFrames--;
                continue;
            }

            const auto& playerLocation =
                manager.template GetComponent<LocationComponent>(playerID);

            const auto& playerCollision =
                manager.template GetComponent<CollisionComponent>(playerID);

            Rect playerBounds =
                CollisionMath::WorldBounds(playerLocation, playerCollision);

            for (EntityID enemyID : enemies.mOwners) {
                const auto& enemyHealth =
                    manager.template GetComponent<HealthComponent>(enemyID);

                if (enemyHealth.dead || enemyHealth.health <= 0) {
                    continue;
                }

                const auto& enemyLocation =
                    manager.template GetComponent<LocationComponent>(enemyID);

                const auto& enemyCollision =
                    manager.template GetComponent<CollisionComponent>(enemyID);

                Rect enemyBounds =
                    CollisionMath::WorldBounds(enemyLocation, enemyCollision);

                // Detect contact using overlapping world-space AABBs.
                if (!CollisionMath::Overlaps(playerBounds, enemyBounds)) {
                    continue;
                }

                const auto& enemy =
                    manager.template GetComponent<EnemyComponent>(enemyID);

                health.health -= enemy.contactDamage;

                // Clamp health to zero. Death handling is performed
                // separately by HealthSystem.
                if (health.health < 0) {
                    health.health = 0;
                }

                // Start a new invincibility period after taking damage.
                health.invincibleFrames = health.damageCooldownFrames;
                if (health.health > 0) scene->GetSoundManager().GetSound("hit").play();

                std::cout << "Player HP: "
                          << health.health << "/"
                          << health.maxHealth << "\n";

                // Prevent multiple enemies from damaging the same player
                // within a single frame.
                break;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine