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

            // Process each death only once.
            if (health.dead || health.health > 0) {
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

            // Handle player death.
            if (manager.template HasComponent<InputComponent>(id)) {
                std::cout << "Game Over!\n";
                std::cout << "Press R to restart.\n";
                continue;
            }

            int ammoDrop = 0;

            if (manager.template HasComponent<EnemyComponent>(id)) {
                const auto& enemy =
                    manager.template GetComponent<EnemyComponent>(id);

                ammoDrop = enemy.ammoDrop;

                std::cout << "Enemy defeated!\n";
            }
            else if (manager.template HasComponent<SupplyComponent>(id)) {
                const auto& supply =
                    manager.template GetComponent<SupplyComponent>(id);

                ammoDrop = supply.ammoDrop;

                std::cout << "Supply box destroyed!\n";
            }

            if (!manager.template HasComponent<DestructibleComponent>(id)) {
                continue;
            }

            // Copy the drop position before creating another entity.
            Point2D dropPosition =
                manager.template GetComponent<LocationComponent>(id).loc;

            const auto& sprite =
                manager.template GetComponent<SpriteComponent>(id);

            // Center the pickup inside the destroyed entity.
            dropPosition.x += sprite.bounds.topLeft.x + (sprite.bounds.width - 30.0f) / 2.0f;
            dropPosition.y += sprite.bounds.topLeft.y + (sprite.bounds.height - 30.0f) / 2.0f;

            // Disable the entity without deleting it.
            manager.template RemoveComponent<SpriteComponent>(id);
            manager.template RemoveComponent<CollisionComponent>(id);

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