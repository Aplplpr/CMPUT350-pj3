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

// Restores the initial gameplay state without recreating the scene.
// Removes temporary entities and restores persistent entities using
// their stored initial component values.
template <typename... Components>
class LevelResetSystem : public System<Components...> {
public:
    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("LevelResetSystem");
        return name;
    }

    // Resets the current level when R is pressed.
    // Restores positions, health, ammunition, destructible objects,
    // collision states, and exit states.
    // Initial sprite and respawn data must belong to the current scene.
    // Removing entities or components may invalidate existing references.
    // Returns kContinue without replacing the current scene.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        bool resetRequested = false;

        // Detect a new key press to avoid resetting every frame
        // while the R key is held.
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

        // Remove temporary bullet entities.
        // Remove from the back because entity removal modifies storage.
        auto& bullets =
            manager.template GetComponentStorage<BulletComponent>();

        while (!bullets.mOwners.empty()) {
            manager.RemoveEntity(bullets.mOwners.back());
        }

        // Remove all remaining ammo pickups from the previous attempt.
        auto& pickups =
            manager.template GetComponentStorage<PickupComponent>();

        while (!pickups.mOwners.empty()) {
            manager.RemoveEntity(pickups.mOwners.back());
        }

        // Restore initial positions using RespawnComponent.
        // Reset movement and collision history to prevent previous-frame
        // states from affecting the restarted level.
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

        // Restore health and clear death and invincibility states.
        auto& healthComponents =
            manager.template GetComponentStorage<HealthComponent>();

        for (auto& health : healthComponents.mStorage) {
            health.health = health.maxHealth;
            health.dead = false;
            health.invincibleFrames = 0;
        }

        // Restore destroyed enemies and supply boxes using their saved
        // sprite and collision components instead of creating new entities.
        // Their original SpriteIDs remain valid in the current scene.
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

        // Restore the initial ammunition budget and clear shooting cooldown.
        auto& shooters =
            manager.template GetComponentStorage<ShootingComponent>();

        for (auto& shooting : shooters.mStorage) {
            shooting.ammo = shooting.initialAmmo;
            shooting.cooldown = 0;
        }

        // Reset all exits and mechanism doors, including permanently
        // unlocked doors from the previous attempt.
        // Restore their locked sprites and missing collision components.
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