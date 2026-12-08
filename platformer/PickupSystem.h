#pragma once

#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "SpriteComponent.h"
#include "HealthComponent.h"
#include "ShootingComponent.h"
#include "PickupComponent.h"

namespace ECSEngine {

template <typename... Components>
class PickupSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("PickupSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& shooters =
            manager.template GetComponentStorage<ShootingComponent>();

        auto& pickups =
            manager.template GetComponentStorage<PickupComponent>();

        for (EntityID playerID : shooters.mOwners) {
            const auto& health =
                manager.template GetComponent<HealthComponent>(playerID);

            if (health.dead || health.health <= 0) {
                continue;
            }

            auto& shooting =
                manager.template GetComponent<ShootingComponent>(playerID);

            const auto& playerLocation =
                manager.template GetComponent<LocationComponent>(playerID);

            const auto& playerCollision =
                manager.template GetComponent<CollisionComponent>(playerID);

            Rect playerBounds =
                CollisionMath::WorldBounds(playerLocation, playerCollision);

            size_t i = 0;

            while (i < pickups.mStorage.size()) {
                EntityID pickupID = pickups.mOwners[i];

                const auto& location =
                    manager.template GetComponent<LocationComponent>(pickupID);

                const auto& sprite =
                    manager.template GetComponent<SpriteComponent>(pickupID);

                Rect pickupBounds = sprite.bounds;

                pickupBounds.topLeft.x += location.loc.x;
                pickupBounds.topLeft.y += location.loc.y;

                if (CollisionMath::Overlaps(playerBounds, pickupBounds)) {
                    int ammoAmount = pickups.mStorage[i].ammoAmount;

                    shooting.ammo += ammoAmount;
                    scene->GetSoundManager().GetSound("ammo_pickup").play();

                    std::cout << "Picked up "
                              << ammoAmount << " ammo!\n";

                    std::cout << "Ammo: "
                              << shooting.ammo << "\n";

                    manager.RemoveEntity(pickupID);
                }
                else {
                    i++;
                }
            }
        }

        return kContinue;
    }
};

}  // namespace ECSEngine