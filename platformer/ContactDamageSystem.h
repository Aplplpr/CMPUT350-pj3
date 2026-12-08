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

template <typename... Components>
class ContactDamageSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("ContactDamageSystem");
        return name;
    }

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

            // Update the player's damage cooldown.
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

                if (!CollisionMath::Overlaps(playerBounds, enemyBounds)) {
                    continue;
                }

                const auto& enemy =
                    manager.template GetComponent<EnemyComponent>(enemyID);

                health.health -= enemy.contactDamage;

                if (health.health < 0) {
                    health.health = 0;
                }

                health.invincibleFrames = health.damageCooldownFrames;
                if (health.health > 0) scene->GetSoundManager().GetSound("hit").play();

                std::cout << "Player HP: "
                          << health.health << "/"
                          << health.maxHealth << "\n";

                // Only take damage from one enemy per frame.
                break;
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine