#pragma once

#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "Keyboard.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "ShootingComponent.h"
#include "BulletComponent.h"
#include "ExitComponent.h"
#include "HealthComponent.h"
#include "PickupComponent.h"
#include "DestructibleComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

template <typename... Components>
class LevelResetSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("LevelResetSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        bool resetRequested = false;

        // Reset once when R is pressed.
        for (const auto& input : inputs.mStorage) {
            if (input.keydown[Key::R] &&
                !input.lastKeydown[Key::R]) {

                resetRequested = true;
                break;
            }
        }

        if (!resetRequested) {
            return kContinue;
        }

        scene->GetSoundManager().StopAll();
        scene->GetSoundManager().GetSound("menu_confirm").play();

        // Remove all existing bullets.
        auto& bullets =
            manager.template GetComponentStorage<BulletComponent>();

        while (!bullets.mOwners.empty()) {
            manager.RemoveEntity(bullets.mOwners.back());
        }

        // Remove all remaining ammo pickups.
        auto& pickups =
            manager.template GetComponentStorage<PickupComponent>();

        while (!pickups.mOwners.empty()) {
            manager.RemoveEntity(pickups.mOwners.back());
        }

        // Restore the initial positions of the player and crates.
        auto& respawns =
            manager.template GetComponentStorage<RespawnComponent>();

        for (size_t i = 0; i < respawns.mStorage.size(); i++) {
            EntityID id = respawns.mOwners[i];

            const auto& respawn = respawns.mStorage[i];

            if (manager.template HasComponent<LocationComponent>(id)) {
                auto& location =
                    manager.template GetComponent<LocationComponent>(id);

                location.loc = respawn.loc;
            }

            if (manager.template HasComponent<MovementComponent>(id)) {
                auto& movement =
                    manager.template GetComponent<MovementComponent>(id);

                movement.velocity = Point2D(0.0f, 0.0f);
            }

            if (manager.template HasComponent<CollisionComponent>(id)) {
                auto& collision =
                    manager.template GetComponent<CollisionComponent>(id);

                collision.onGround = false;
                collision.onCeiling = false;
                collision.onLeftWall = false;
                collision.onRightWall = false;

                collision.previousOnGround = false;
                collision.previousOnCeiling = false;
                collision.previousOnLeftWall = false;
                collision.previousOnRightWall = false;

                collision.hasPreviousCollisionBox = false;
            }
        }

        // Restore the health of all permanent entities.
        auto& healthComponents =
            manager.template GetComponentStorage<HealthComponent>();

        for (auto& health : healthComponents.mStorage) {
            health.health = health.maxHealth;
            health.dead = false;
            health.invincibleFrames = 0;
        }

        // Restore destroyed enemies and supply boxes.
        auto& destructibles =
            manager.template GetComponentStorage<DestructibleComponent>();

        for (size_t i = 0; i < destructibles.mStorage.size(); i++) {
            EntityID id = destructibles.mOwners[i];

            const auto& destructible = destructibles.mStorage[i];

            if (manager.template HasComponent<SpriteComponent>(id)) {
                manager.template GetComponent<SpriteComponent>(id) =
                    destructible.originalSprite;
            }
            else {
                manager.AddComponent(id, destructible.originalSprite);
            }

            CollisionComponent collision =
                destructible.originalCollision;

            collision.hasPreviousCollisionBox = false;

            if (manager.template HasComponent<CollisionComponent>(id)) {
                manager.template GetComponent<CollisionComponent>(id) = collision;
            }
            else {
                manager.AddComponent(id, collision);
            }
        }

        std::cout << "Player health restored!\n";

        // Restore ammo and shooting cooldown.
        auto& shooters =
            manager.template GetComponentStorage<ShootingComponent>();

        for (auto& shooting : shooters.mStorage) {
            shooting.ammo = shooting.initialAmmo;
            shooting.cooldown = 0;
        }

        // Allow the player to complete the level again.
        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        for (size_t i = 0; i < exits.mStorage.size(); i++) {
            EntityID id = exits.mOwners[i];
            auto& exit = exits.mStorage[i];
            exit.completed = false;
            exit.unlocked = false;
            manager.template GetComponent<SpriteComponent>(id).textureID = exit.lockedSpriteID;

            if (!manager.template HasComponent<CollisionComponent>(id)) {
                CollisionComponent collision;
                collision.kind = CollisionKind::Terrain;
                collision.staticEntity = true;
                collision.collisionBox = exit.collisionBox;
                manager.AddComponent(id, collision);
            }
        }

        std::cout << "Level restarted!\n";

        for (const auto& shooting : shooters.mStorage) {
            std::cout << "Ammo: " << shooting.ammo << "\n";
        }

        return kContinue;
    }
};

}  // namespace ECSEngine