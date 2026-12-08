#pragma once

#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "Keyboard.h"
#include "ShootingComponent.h"
#include "BulletComponent.h"
#include "HealthComponent.h"

namespace ECSEngine {

// Handles directional shooting, ammunition consumption, shooting cooldowns,
// bullet creation, and attack animation.
template <typename... Components>
class ShootingSystem : public System<Components...> {
public:
    // bulletSpriteID must refer to a registered sprite in the current
    // scene's SpriteManager and remain valid while this system is in use.
    explicit ShootingSystem(SpriteID bulletSpriteID)
        : mBulletSpriteID(bulletSpriteID) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("ShootingSystem");
        return name;
    }

    // Processes shooting input for valid, living entities.
    // Each successful shot creates a bullet, consumes one unit of ammo,
    // resets the cooldown, and triggers sound and animation.
    // The scene must provide registered "shoot" and "empty" sounds.
    // Returns kContinue after processing all shooters.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();
        auto& shooters =
            manager.template GetComponentStorage<ShootingComponent>();

        for (size_t i = 0; i < shooters.mStorage.size(); i++) {
            EntityID id = shooters.mOwners[i];

            if (!manager.IsValidEntity(id)) continue;
            if (!manager.template HasComponent<InputComponent>(id)) continue;
            if (!manager.template HasComponent<LocationComponent>(id)) continue;

            // Dead players cannot shoot.
            if (manager.template HasComponent<HealthComponent>(id)) {
                const auto& health =
                    manager.template GetComponent<HealthComponent>(id);

                if (health.dead || health.health <= 0) {
                    continue;
                }
            }

            auto& shooting = shooters.mStorage[i];

            // Update shooting cooldown in frames.
            if (shooting.cooldown > 0) {
                shooting.cooldown--;
            }

            if (shooting.ammo <= 0) {
                const auto& input = manager.template GetComponent<InputComponent>(id);

                // Play the empty-ammo sound only on a new key press.
                bool pressed = (input.keydown[Key::Up] && !input.lastKeydown[Key::Up]) ||
                               (input.keydown[Key::Down] && !input.lastKeydown[Key::Down]) ||
                               (input.keydown[Key::Left] && !input.lastKeydown[Key::Left]) ||
                               (input.keydown[Key::Right] && !input.lastKeydown[Key::Right]);
                if (pressed) scene->GetSoundManager().GetSound("empty").play();
                continue;
            }

            if (shooting.cooldown > 0) continue;

            const auto& input =
                manager.template GetComponent<InputComponent>(id);

            Point2D direction(0.0f, 0.0f);

            // Only allow four cardinal shooting directions.
            // The ordered conditions ensure only one direction is selected.
            if (input.keydown[Key::Up]) {
                direction.y = -1.0f;
            }
            else if (input.keydown[Key::Down]) {
                direction.y = 1.0f;
            }
            else if (input.keydown[Key::Left]) {
                direction.x = -1.0f;
            }
            else if (input.keydown[Key::Right]) {
                direction.x = 1.0f;
            }
            else {
                continue;
            }

            Point2D playerPosition =
                manager.template GetComponent<LocationComponent>(id).loc;

            SpawnBullet(scene, playerPosition, direction);

            shooting.ammo--;
            scene->GetSoundManager().GetSound("shoot").play();
            shooting.cooldown = shooting.cooldownFrames;

            // Start the attack animation after a successful shot.
            if (manager.template HasComponent<SpriteComponent>(id)) {
                auto& sprite =
                    manager.template GetComponent<SpriteComponent>(id);

                if (sprite.directionalAnimation) {
                    if (direction.x > 0.0f) {
                        sprite.facing = FacingDirection::Right;
                    }
                    else if (direction.x < 0.0f) {
                        sprite.facing = FacingDirection::Left;
                    }
                    else if (direction.y < 0.0f) {
                        sprite.facing = FacingDirection::Up;
                    }
                    else {
                        sprite.facing = FacingDirection::Down;
                    }

                    sprite.animationState = AnimationState::Attack;
                    sprite.animationFrame = 0;
                    sprite.frameTimer = 0;
                    sprite.animationFinished = false;
                }
            }

            std::cout << "Ammo: " << shooting.ammo << "\n";
        }

        return kContinue;
    }

private:
    SpriteID mBulletSpriteID;
    float mBulletSpeed = 640.0f;

    // Creates a bullet near the player's center in world coordinates.
    // direction must be a cardinal unit vector.
    // The scene's EntityManager owns the created entity and its components.
    // The bullet uses a sprite registered in the same scene's SpriteManager.
    void SpawnBullet(SceneView<Components...>* scene,
                     Point2D playerPosition, Point2D direction) {

        auto& manager = scene->GetEntityManager();

        EntityID bulletID = manager.CreateEntity("Bullet");

        LocationComponent location;

        location.loc.x = playerPosition.x + 26.0f;
        location.loc.y = playerPosition.y + 26.0f;

        manager.AddComponent(bulletID, location);

        MovementComponent movement;
        movement.velocity.x = direction.x * mBulletSpeed;
        movement.velocity.y = direction.y * mBulletSpeed;

        manager.AddComponent(bulletID, movement);

        SpriteComponent sprite;
        sprite.textureID = mBulletSpriteID;
        sprite.worldSpace = true;
        sprite.animated = false;
        sprite.layer = 11;

        // Adjust sprite rotation and bounds to match the shooting direction.
        if (direction.y < 0.0f) {
            sprite.rotation = 0;
            sprite.bounds = {{2.0f, -6.0f}, 8.0f, 24.0f};
        }
        else if (direction.x > 0.0f) {
            sprite.rotation = 90;
            sprite.bounds = {{-6.0f, 2.0f}, 24.0f, 8.0f};
        }
        else if (direction.y > 0.0f) {
            sprite.rotation = 180;
            sprite.bounds = {{2.0f, -6.0f}, 8.0f, 24.0f};
        }
        else if (direction.x < 0.0f) {
            sprite.rotation = 270;
            sprite.bounds = {{-6.0f, 2.0f}, 24.0f, 8.0f};
        }

        manager.AddComponent(bulletID, sprite);

        BulletComponent bullet;
        bullet.direction = direction;
        bullet.previousPosition = location.loc;

        manager.AddComponent(bulletID, bullet);
    }
};

}  // namespace ECSEngine