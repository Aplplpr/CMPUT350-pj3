#pragma once

#include <iostream>

#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "SpriteComponent.h"
#include "BulletComponent.h"
#include "CrateComponent.h"
#include "ExitComponent.h"
#include "HealthComponent.h"
#include "EnemyComponent.h"
#include "SupplyComponent.h"

namespace ECSEngine {

// Handles projectile collisions, crate movement, target damage,
// and bullet lifetime management.
template <typename... Components>
class BulletSystem : public System<Components...> {
public:
    // Stores a copy of the map bounds in world coordinates.
    // Used to restrict bullet and crate movement.
    explicit BulletSystem(Rect mapBounds)
        : mMapBounds(mapBounds) {}

    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("BulletSystem");
        return name;
    }

    // Processes the movement path and lifetime of each bullet.
    // May update crate positions, damage targets, and remove bullet entities.
    // Bullets must have LocationComponent and SpriteComponent.
    // The scene owns all accessed entities and components.
    // Returns kContinue after processing all active bullets.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();
        auto& bullets =
            manager.template GetComponentStorage<BulletComponent>();

        size_t i = 0;

        // Removing an entity may change the compact component storage.
        // Keep the same index after removal to avoid skipping another bullet.
        while (i < bullets.mStorage.size()) {
            EntityID id = bullets.mOwners[i];

            auto& bullet = bullets.mStorage[i];

            const auto& location =
                manager.template GetComponent<LocationComponent>(id);

            const auto& sprite =
                manager.template GetComponent<SpriteComponent>(id);

            // Build the bullet's previous and current world bounds.
            Rect previousBounds = sprite.bounds;
            previousBounds.topLeft.x += bullet.previousPosition.x;
            previousBounds.topLeft.y += bullet.previousPosition.y;

            Rect currentBounds = sprite.bounds;
            currentBounds.topLeft.x += location.loc.x;
            currentBounds.topLeft.y += location.loc.y;

            EntityID hitID = id;

            bool hit = FindFirstHit(
                manager, previousBounds, currentBounds, hitID
            );

            if (hit) {
                // Push movable crates.
                if (manager.template HasComponent<CrateComponent>(hitID)) {
                    if (TryPushCrate(manager, hitID, bullet.direction)) {
                        scene->GetSoundManager().GetSound("crate_push_alt").play();
                    }
                }

                // Damage enemies and destructible supply boxes.
                else if (manager.template HasComponent<HealthComponent>(hitID)) {
                    auto& health =
                        manager.template GetComponent<HealthComponent>(hitID);

                    if (!health.dead && health.health > 0) {
                        health.health--;
                        if (health.health > 0) scene->GetSoundManager().GetSound("hit").play();

                        std::cout << "Target HP: "
                                << health.health << "/"
                                << health.maxHealth << "\n";
                    }
                }

                // Destroy the bullet after its first hit.
                manager.RemoveEntity(id);
                continue;
            }

            // Update bullet lifetime in frames.
            bullet.lifeFrames--;

            if (bullet.lifeFrames <= 0 ||
                !InsideMap(currentBounds)) {

                manager.RemoveEntity(id);
                continue;
            }

            // Save the position for the next frame's collision test.
            bullet.previousPosition = location.loc;
            i++;
        }

        return kContinue;
    }

private:
    Rect mMapBounds;

    // Returns true if the entire rectangle lies within the map bounds.
    // Both rectangles are expressed in world coordinates.
    bool InsideMap(const Rect& bounds) const {
        return bounds.topLeft.x >= mMapBounds.topLeft.x &&
               bounds.topLeft.y >= mMapBounds.topLeft.y &&
               bounds.topLeft.x + bounds.width <=
                   mMapBounds.topLeft.x + mMapBounds.width &&
               bounds.topLeft.y + bounds.height <=
                   mMapBounds.topLeft.y + mMapBounds.height;
    }

    // Finds the earliest collision along the bullet's movement path.
    // previousBounds and currentBounds are world-space rectangles.
    // Returns true and writes the target EntityID to hitID if a hit is found.
    // Otherwise, returns false and leaves hitID unchanged.
    // Does not modify or remove any entities.
    bool FindFirstHit(EntityManager<Components...>& manager,
                      const Rect& previousBounds,
                      const Rect& currentBounds,
                      EntityID& hitID) {

        auto& colliders =
            manager.template GetComponentStorage<CollisionComponent>();

        bool found = false;
        float earliestTime = 2.0f;

        for (size_t i = 0; i < colliders.mStorage.size(); i++) {
            EntityID targetID = colliders.mOwners[i];

            if (!manager.IsValidEntity(targetID)) continue;
            if (!manager.template HasComponent<LocationComponent>(targetID)) {
                continue;
            }

            const auto& collision = colliders.mStorage[i];

            // Bullets can hit terrain, enemies and supply boxes.
            bool isEnemy =
                manager.template HasComponent<EnemyComponent>(targetID);

            bool isSupply =
                manager.template HasComponent<SupplyComponent>(targetID);

            if (collision.kind != CollisionKind::Terrain &&
                !isEnemy && !isSupply) {

                continue;
            }

            const auto& location =
                manager.template GetComponent<LocationComponent>(targetID);

            Rect targetBounds =
                CollisionMath::WorldBounds(location, collision);

            bool hit = false;
            float hitTime = 2.0f;

            // Swept AABB prevents fast-moving bullets from passing through
            // targets between frames. Check initial overlap separately.
            if (CollisionMath::Overlaps(previousBounds, targetBounds)) {
                hit = true;
                hitTime = 0.0f;
            }
            else {
                auto sweep = CollisionMath::SweptAABB(
                    previousBounds, currentBounds,
                    targetBounds, targetBounds
                );

                if (sweep.hit) {
                    hit = true;
                    hitTime = sweep.time;
                }
                else if (CollisionMath::Overlaps(currentBounds, targetBounds)) {
                    hit = true;
                    hitTime = 1.0f;
                }
            }

            // Keep only the earliest collision along the movement path.
            if (hit && hitTime < earliestTime) {
                earliestTime = hitTime;
                hitID = targetID;
                found = true;
            }
            else if (hit && found && hitTime == earliestTime) {
                // Prefer a non-crate target when hit times are equal.
                if (!manager.template HasComponent<CrateComponent>(targetID)) {
                    hitID = targetID;
                }
            }
        }

        return found;
    }

    // Attempts to move a crate by one tile in a cardinal direction.
    // crateID must identify an entity with CrateComponent,
    // LocationComponent, and CollisionComponent.
    // direction must be a cardinal unit vector.
    // Returns true and updates the crate's position if the destination
    // is valid, or returns false without changing its position.
    bool TryPushCrate(EntityManager<Components...>& manager,
                      EntityID crateID,
                      const Point2D& direction) {

        const auto& crate =
            manager.template GetComponent<CrateComponent>(crateID);

        auto& location =
            manager.template GetComponent<LocationComponent>(crateID);

        const auto& collision =
            manager.template GetComponent<CollisionComponent>(crateID);

        float offsetX = direction.x * crate.tileWidth;
        float offsetY = direction.y * crate.tileHeight;

        // Calculate the crate's destination bounds before moving it.
        Rect targetBounds =
            CollisionMath::WorldBounds(location, collision);

        targetBounds.topLeft.x += offsetX;
        targetBounds.topLeft.y += offsetY;

        // Do not allow crates to leave the map.
        if (!InsideMap(targetBounds)) {
            return false;
        }

        // Locked doors and final exits block crate movement.
        // Unlocked non-final doors are ignored in this check.
        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        for (EntityID exitID : exits.mOwners) {
            const auto& exit =
                manager.template GetComponent<ExitComponent>(exitID);

            if (!exit.finalExit && exit.unlocked) continue;

            const auto& exitLocation =
                manager.template GetComponent<LocationComponent>(exitID);

            Rect exitBounds = exit.collisionBox;

            exitBounds.topLeft.x += exitLocation.loc.x;
            exitBounds.topLeft.y += exitLocation.loc.y;

            if (CollisionMath::Overlaps(targetBounds, exitBounds)) {
                return false;
            }
        }

        auto& colliders =
            manager.template GetComponentStorage<CollisionComponent>();

        for (size_t i = 0; i < colliders.mStorage.size(); i++) {
            EntityID otherID = colliders.mOwners[i];

            // Ignore the crate itself.
            if (otherID == crateID) continue;
            if (!manager.IsValidEntity(otherID)) continue;
            if (!manager.template HasComponent<LocationComponent>(otherID)) {
                continue;
            }

            const auto& otherCollision = colliders.mStorage[i];

            const auto& otherLocation =
                manager.template GetComponent<LocationComponent>(otherID);

            Rect otherBounds =
                CollisionMath::WorldBounds(otherLocation, otherCollision);

            // Reject destinations overlapping any other valid collider.
            if (CollisionMath::Overlaps(targetBounds, otherBounds)) {
                return false;
            }
        }

        // Move exactly one tile after all destination checks have passed.
        location.loc.x += offsetX;
        location.loc.y += offsetY;

        return true;
    }
};

}  // namespace ECSEngine