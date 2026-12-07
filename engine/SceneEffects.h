#pragma once

#include <filesystem>
#include <string>
#include <type_traits>
#include <unordered_map>
#include "EntityManager.h"
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "InputComponent.h"
#include "CameraComponent.h"
#include "ShaderManager.h"
#include "ParticleEmitter.h"
#include "WindowManager.h"

namespace ECSEngine {

struct ShootingComponent;
struct HealthComponent;
struct EnemyComponent;
struct SupplyComponent;
struct GoalComponent;
struct PickupComponent;
struct BulletComponent;
struct CrateComponent;

template <typename... Components>
class SceneEffects {
public:
    bool BeginFrame(EntityManager<Components...>& manager, WindowManager& windowManager, ShaderManager& shaders, ParticleEmitter& particles) {
        if constexpr (HasType<ShootingComponent> && HasType<HealthComponent> && HasType<EnemyComponent> && HasType<SupplyComponent> && HasType<GoalComponent> && HasType<PickupComponent> && HasType<BulletComponent> && HasType<CrateComponent>) {
            auto& players = manager.template GetComponentStorage<ShootingComponent>();
            if (players.mOwners.empty()) return false;

            if (!mStarted) {
                std::filesystem::path directory = std::filesystem::exists("assets/shaders") ? "assets/shaders" : "../assets/shaders";
                if (!shaders.HasShader("flash")) shaders.RegisterShader((directory / "flash.frag").string(), "flash");
                if (!shaders.HasShader("glow")) shaders.RegisterShader((directory / "glow.frag").string(), "glow");
                mStarted = true;
            }

            mResetRequested = false;
            for (EntityID id : players.mOwners) {
                if (manager.template HasComponent<InputComponent>(id)) {
                    const auto& input = manager.template GetComponent<InputComponent>(id);
                    size_t key = static_cast<size_t>(sf::Keyboard::Scancode::R);
                    mResetRequested = mResetRequested || (input.keydown[key] && !input.lastKeydown[key]);
                }
            }

            bool hasCamera = false;
            if constexpr (HasType<CameraComponent>) {
                hasCamera = !manager.template GetComponentStorage<CameraComponent>().mOwners.empty();
            }
            if (!hasCamera) {
                Point2D target = Center(manager, players.mOwners.front());
                Point2D camera = windowManager.GetWorldCenter();
                camera.x += (target.x - camera.x) * 0.1f;
                camera.y += (target.y - camera.y) * 0.1f;
                windowManager.SetWorldCenter(camera);
            }

            Observe(manager, particles);
            return true;
        }
        return false;
    }

    bool AfterSystem(const std::string& name, EntityManager<Components...>& manager, ParticleEmitter& particles) {
        if constexpr (HasType<ShootingComponent> && HasType<HealthComponent> && HasType<EnemyComponent> && HasType<SupplyComponent> && HasType<GoalComponent> && HasType<PickupComponent> && HasType<BulletComponent> && HasType<CrateComponent>) {
            if (name != "MovementSystem" && name != "ShootingSystem" && name != "BulletSystem" && name != "HealthSystem" && name != "PickupSystem" && name != "ContactDamageSystem" && name != "LevelResetSystem" && name != "GoalSystem") return false;

            bool reset = name == "LevelResetSystem" && mResetRequested;
            if (reset) {
                mHealth.clear();
                mPickups.clear();
                mBullets.clear();
                mCrates.clear();
            }
            Observe(manager, particles);
            return reset;
        }
        return false;
    }

private:
    template <typename T>
    static constexpr bool HasType = (std::is_same_v<T, Components> || ...);

    struct HealthState {
        int health;
        bool dead;
        Point2D position;
        bool supply;
    };

    struct BulletState {
        Point2D position;
        int life;
    };

    bool mStarted = false;
    bool mResetRequested = false;
    std::unordered_map<EntityID, HealthState> mHealth;
    std::unordered_map<EntityID, Point2D> mPickups;
    std::unordered_map<EntityID, BulletState> mBullets;
    std::unordered_map<EntityID, Point2D> mCrates;

    Point2D Center(EntityManager<Components...>& manager, EntityID id) {
        Point2D position = manager.template GetComponent<LocationComponent>(id).loc;
        if (manager.template HasComponent<SpriteComponent>(id)) {
            const auto& sprite = manager.template GetComponent<SpriteComponent>(id);
            position.x += sprite.bounds.topLeft.x + sprite.bounds.width / 2.f;
            position.y += sprite.bounds.topLeft.y + sprite.bounds.height / 2.f;
        }
        return position;
    }

    void Observe(EntityManager<Components...>& manager, ParticleEmitter& particles) {
        auto& health = manager.template GetComponentStorage<HealthComponent>();
        std::unordered_map<EntityID, HealthState> nextHealth;
        for (size_t i = 0; i < health.mStorage.size(); i++) {
            EntityID id = health.mOwners[i];
            const auto& current = health.mStorage[i];
            Point2D position = Center(manager, id);
            bool supply = manager.template HasComponent<SupplyComponent>(id);
            auto previous = mHealth.find(id);

            if (previous != mHealth.end()) {
                if (!manager.template HasComponent<SpriteComponent>(id)) position = previous->second.position;
                if (current.health < previous->second.health) {
                    if (manager.template HasComponent<SpriteComponent>(id)) {
                        manager.template GetComponent<SpriteComponent>(id).flashFrames = 10;
                    }
                    particles.EmitBurst(position, sf::Color(255, 100, 70), 10);
                }
                if (current.dead && !previous->second.dead) {
                    particles.EmitBurst(position, supply ? sf::Color(255, 210, 80) : sf::Color(255, 80, 60), 24);
                }
            }

            if (supply && manager.template HasComponent<SpriteComponent>(id)) {
                manager.template GetComponent<SpriteComponent>(id).shaderName = "glow";
            }
            nextHealth.emplace(id, HealthState{current.health, current.dead, position, supply});
        }
        mHealth.swap(nextHealth);

        auto& goals = manager.template GetComponentStorage<GoalComponent>();
        for (size_t i = 0; i < goals.mStorage.size(); i++) {
            EntityID id = goals.mOwners[i];
            if (manager.template HasComponent<SpriteComponent>(id)) {
                manager.template GetComponent<SpriteComponent>(id).shaderName = goals.mStorage[i].occupied ? "" : "glow";
            }
        }

        for (const auto& previous : mPickups) {
            if (!manager.template HasComponent<PickupComponent>(previous.first)) {
                particles.EmitBurst(previous.second, sf::Color(255, 215, 60), 16);
            }
        }
        mPickups.clear();
        auto& pickups = manager.template GetComponentStorage<PickupComponent>();
        for (EntityID id : pickups.mOwners) {
            mPickups.emplace(id, Center(manager, id));
        }

        for (const auto& previous : mBullets) {
            if (!manager.template HasComponent<BulletComponent>(previous.first) && previous.second.life > 1) {
                particles.EmitBurst(previous.second.position, sf::Color(255, 230, 160), 6);
            }
        }
        mBullets.clear();
        auto& bullets = manager.template GetComponentStorage<BulletComponent>();
        for (size_t i = 0; i < bullets.mStorage.size(); i++) {
            mBullets.emplace(bullets.mOwners[i], BulletState{Center(manager, bullets.mOwners[i]), bullets.mStorage[i].lifeFrames});
        }

        std::unordered_map<EntityID, Point2D> nextCrates;
        auto& crates = manager.template GetComponentStorage<CrateComponent>();
        for (EntityID id : crates.mOwners) {
            Point2D position = Center(manager, id);
            auto previous = mCrates.find(id);
            if (previous != mCrates.end() && (position.x != previous->second.x || position.y != previous->second.y)) {
                particles.EmitBurst(position, sf::Color(190, 160, 110), 8);
            }
            nextCrates.emplace(id, position);
        }
        mCrates.swap(nextCrates);
    }
};

}
