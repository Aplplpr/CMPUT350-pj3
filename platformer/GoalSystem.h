#pragma once

#include <cmath>
#include <iostream>
#include "Scene.h"
#include "SystemManager.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "CollisionComponent.h"
#include "CollisionSystem.h"
#include "CrateComponent.h"
#include "GoalComponent.h"
#include "ExitComponent.h"
#include "InputComponent.h"
#include "HealthComponent.h"

namespace ECSEngine {

// Tracks goal occupancy, controls mechanism doors and final exits,
// and detects level completion.
template <typename... Components>
class GoalSystem : public System<Components...> {
public:
    // Returns the system name with static lifetime.
    const std::string& GetName() const override {
        static const std::string name("GoalSystem");
        return name;
    }

    // Updates goal occupancy and exit states based on crate positions.
    // Goals and crates require LocationComponent, while exits also
    // require SpriteComponent and registered locked/unlocked SpriteIDs.
    // May modify exit sprites and add or remove collision components.
    // All accessed resources belong to the current scene.
    // Returns kContinue; scene transitions are handled separately.
    tSystemReturn Run(EngineView<Components...>*,
                      SceneView<Components...>* scene) override {

        auto& manager = scene->GetEntityManager();

        auto& goals =
            manager.template GetComponentStorage<GoalComponent>();

        auto& crates =
            manager.template GetComponentStorage<CrateComponent>();

        int occupiedCount = 0;

        // Recalculate goal occupancy each frame from crate positions.
        for (size_t i = 0; i < goals.mStorage.size(); i++) {
            EntityID goalID = goals.mOwners[i];

            auto& goal = goals.mStorage[i];

            const auto& goalLocation =
                manager.template GetComponent<LocationComponent>(goalID);

            bool wasOccupied = goal.occupied;
            goal.occupied = false;

            for (EntityID crateID : crates.mOwners) {
                const auto& crateLocation =
                    manager.template GetComponent<LocationComponent>(crateID);

                if (SameTile(goalLocation.loc, crateLocation.loc)) {
                    goal.occupied = true;
                    break;
                }
            }

            if (goal.occupied) {
                occupiedCount++;
                if (!wasOccupied) scene->GetSoundManager().GetSound("goal").play();
            }
        }

        bool allOccupied =
            !goals.mStorage.empty() &&
            static_cast<size_t>(occupiedCount) == goals.mStorage.size();

        // Update each exit according to its assigned goal group.
        auto& exits =
            manager.template GetComponentStorage<ExitComponent>();

        for (size_t i = 0; i < exits.mStorage.size(); i++) {
            EntityID exitID = exits.mOwners[i];

            auto& exit = exits.mStorage[i];

            auto& sprite =
                manager.template GetComponent<SpriteComponent>(exitID);

            bool playerInside = PlayerInsideExit(manager, exitID);

            bool ready = allOccupied;

            // A negative group requires all goals to be occupied.
            // Otherwise, only goals belonging to the same group are required.
            if (exit.group >= 0) {
                int groupCount = 0;
                int groupOccupied = 0;

                for (const auto& goal : goals.mStorage) {
                    if (goal.group == exit.group) {
                        groupCount++;
                        if (goal.occupied) groupOccupied++;
                    }
                }

                ready = groupCount > 0 && groupCount == groupOccupied;
            }

            // Non-final doors remain unlocked once activated,
            // allowing crates to be reused for later objectives.
            if (!exit.finalExit && exit.unlocked) ready = true;

            if (exit.unlocked != ready) {
                exit.unlocked = ready;

                if (exit.unlocked) {
                    scene->GetSoundManager().GetSound(exit.finalExit ? "door_unlock" : "door_open").play();
                    if (exit.finalExit) std::cout << "Exit unlocked!\n";
                    else std::cout << "Door " << exit.group << " opened!\n";
                }
                else {
                    std::cout << "Exit locked!\n";
                }
            }

            // Synchronize the exit's visual appearance and collision state.
            // SpriteIDs must belong to the current scene's SpriteManager.
            if (exit.unlocked) {
                sprite.textureID = exit.unlockedSpriteID;

                manager.template RemoveComponent<CollisionComponent>(exitID);
            }
            else {
                sprite.textureID = exit.lockedSpriteID;

                // Delay restoring collision until the player leaves the exit
                // to avoid creating a solid wall on top of the player.
                if (!playerInside &&
                    !manager.template HasComponent<CollisionComponent>(exitID)) {

                    CollisionComponent collision;
                    collision.kind = CollisionKind::Terrain;
                    collision.staticEntity = true;
                    collision.collisionBox = exit.collisionBox;

                    manager.AddComponent(exitID, collision);
                }
            }

            // Report level completion only once per attempt.
            // LevelTransitionSystem handles the actual scene transition.
            if (exit.finalExit && exit.unlocked && playerInside && !exit.completed && PlayerAlive(manager)) {
                exit.completed = true;

                std::cout << "Level complete!\n";
            }
        }

        return kContinue;
    }

private:
    // Returns true if any input-controlled entity has positive health
    // and is not marked as dead. Does not modify entity state.
    bool PlayerAlive(EntityManager<Components...>& manager) {
        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        for (EntityID playerID : inputs.mOwners) {
            if (!manager.template HasComponent<HealthComponent>(playerID)) {
                continue;
            }

            const auto& health =
                manager.template GetComponent<HealthComponent>(playerID);

            if (!health.dead && health.health > 0) {
                return true;
            }
        }

        return false;
    }

    // Compares two tile-aligned world positions using a small tolerance
    // to account for floating-point precision.
    bool SameTile(const Point2D& a, const Point2D& b) const {
        return std::fabs(a.x - b.x) < 0.01f &&
               std::fabs(a.y - b.y) < 0.01f;
    }

    // Checks whether an eligible player overlaps the exit's world bounds.
    // exitID must identify an entity with LocationComponent and ExitComponent.
    // Uses the stored exit collision box even when its CollisionComponent
    // has been removed after unlocking.
    // Returns true if an eligible player overlaps the exit, otherwise false.
    // Does not modify entities or retain component references.
    bool PlayerInsideExit(EntityManager<Components...>& manager,
                          EntityID exitID) {

        const auto& exitLocation =
            manager.template GetComponent<LocationComponent>(exitID);

        const auto& exit =
            manager.template GetComponent<ExitComponent>(exitID);

        Rect exitBounds = exit.collisionBox;
        exitBounds.topLeft.x += exitLocation.loc.x;
        exitBounds.topLeft.y += exitLocation.loc.y;

        auto& inputs =
            manager.template GetComponentStorage<InputComponent>();

        for (EntityID playerID : inputs.mOwners) {
            // Dead players cannot complete the level.
            if (manager.template HasComponent<HealthComponent>(playerID)) {
                const auto& health =
                    manager.template GetComponent<HealthComponent>(playerID);

                if (health.dead || health.health <= 0) {
                    continue;
                }
            }

            if (!manager.template HasComponent<LocationComponent>(playerID)) {
                continue;
            }

            if (!manager.template HasComponent<CollisionComponent>(playerID)) {
                continue;
            }

            const auto& playerLocation =
                manager.template GetComponent<LocationComponent>(playerID);

            const auto& playerCollision =
                manager.template GetComponent<CollisionComponent>(playerID);

            if (playerCollision.kind != CollisionKind::Player) {
                continue;
            }

            Rect playerBounds =
                CollisionMath::WorldBounds(playerLocation, playerCollision);

            if (CollisionMath::Overlaps(playerBounds, exitBounds)) {
                return true;
            }
        }

        return false;
    }
};

}  // namespace ECSEngine