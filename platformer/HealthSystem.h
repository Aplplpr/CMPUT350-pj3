#pragma once

#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "SpriteComponent.h"
#include "InputComponent.h"
#include "HealthComponent.h"
#include "EnemyComponent.h"
#include "SupplyComponent.h"
#include "PickupComponent.h"
#include "DestructibleComponent.h"

namespace ECSEngine {

template <typename... Components>
class HealthSystem : public System<Components...> {
public:
    explicit HealthSystem(SpriteID pickupSpriteID)
        : mPickupSpriteID(pickupSpriteID) {}

    const std::string& GetName() const override {
        static const std::string name("HealthSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& healthComponents =
            manager.template GetComponentStorage<HealthComponent>();

        for (size_t i = 0; i < healthComponents.mStorage.size(); i++) {
            EntityID id = healthComponents.mOwners[i];

            auto& health = healthComponents.mStorage[i];

            // Finish enemy death animations without processing death twice.
            if (health.dead) {
                if (manager.template HasComponent<EnemyComponent>(id) &&
                    manager.template HasComponent<SpriteComponent>(id)) {
                    const auto& sprite =
                        manager.template GetComponent<SpriteComponent>(id);

                    if (sprite.animationState == AnimationState::Death &&
                        sprite.animationFinished) {
                        manager.template RemoveComponent<SpriteComponent>(id);
                    }
                }
                continue;
            }

            if (health.health > 0) {
                continue;
            }

            health.health = 0;
            health.dead = true;

            // Stop movement immediately.
            if (manager.template HasComponent<MovementComponent>(id)) {
                auto& movement =
                    manager.template GetComponent<MovementComponent>(id);

                movement.velocity = Point2D(0.0f, 0.0f);
            }

            // Start death animation once, keeping the last facing direction.
            bool playDeath = false;
            if (manager.template HasComponent<SpriteComponent>(id)) {
                auto& sprite =
                    manager.template GetComponent<SpriteComponent>(id);

                if (sprite.directionalAnimation) {
                    sprite.animationState = AnimationState::Death;
                    sprite.animationFrame = 0;
                    sprite.frameTimer = 0;
                    sprite.animationFinished = false;
                    sprite.flashFrames = 0;
                    playDeath = true;
                }
            }

            // Handle player death.
            if (manager.template HasComponent<InputComponent>(id)) {
                scene->GetSoundManager().GetSound("death").play();
                std::cout << "Game Over!\n";
                std::cout << "Press R to restart.\n";
                continue;
            }

            int ammoDrop = 0;

            if (manager.template HasComponent<EnemyComponent>(id)) {
                const auto& enemy =
                    manager.template GetComponent<EnemyComponent>(id);

                ammoDrop = enemy.ammoDrop;
                scene->GetSoundManager().GetSound("enemy_down").play();

                std::cout << "Enemy defeated!\n";
            }
            else if (manager.template HasComponent<SupplyComponent>(id)) {
                const auto& supply =
                    manager.template GetComponent<SupplyComponent>(id);

                ammoDrop = supply.ammoDrop;
                scene->GetSoundManager().GetSound("crate_break").play();

                std::cout << "Supply box destroyed!\n";
            }

            if (!manager.template HasComponent<DestructibleComponent>(id)) {
                continue;
            }

            // Copy the drop position before creating another entity.
            Point2D dropPosition =
                manager.template GetComponent<LocationComponent>(id).loc;

            // Center the pickup on the collider, not the padded sprite.
            if (manager.template HasComponent<CollisionComponent>(id)) {
                const auto& collision =
                    manager.template GetComponent<CollisionComponent>(id);

                const auto& box = collision.collisionBox;
                dropPosition.x += box.topLeft.x + (box.width - 30.0f) / 2.0f;
                dropPosition.y += box.topLeft.y + (box.height - 30.0f) / 2.0f;

                manager.template RemoveComponent<CollisionComponent>(id);
            }

            // Keep animated enemies visible until their death animation ends.
            // Supply boxes and non-animated enemies still disappear immediately.
            if ((!playDeath || !manager.template HasComponent<EnemyComponent>(id)) &&
                manager.template HasComponent<SpriteComponent>(id)) {
                manager.template RemoveComponent<SpriteComponent>(id);
            }

            if (ammoDrop > 0) {
                SpawnPickup(scene, dropPosition, ammoDrop);
            }
        }

        return kContinue;
    }

private:
    SpriteID mPickupSpriteID;

    void SpawnPickup(SceneView<Components...>* scene,
                     Point2D position, int ammoAmount) {

        auto& manager = scene->GetEntityManager();

        EntityID id = manager.CreateEntity("AmmoPickup");

        LocationComponent location;
        location.loc = position;
        manager.AddComponent(id, location);

        SpriteComponent sprite;
        sprite.textureID = mPickupSpriteID;
        sprite.bounds = {{0.0f, 0.0f}, 30.0f, 30.0f};
        sprite.worldSpace = true;
        sprite.animated = false;
        sprite.layer = 11;

        manager.AddComponent(id, sprite);

        PickupComponent pickup;
        pickup.ammoAmount = ammoAmount;

        manager.AddComponent(id, pickup);
    }
};

}  // namespace ECSEngine