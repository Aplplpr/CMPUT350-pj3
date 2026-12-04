#pragma once
#include "Scene.h"

#include <bitset>
#include <unordered_map>
#include <cmath>

#include "CameraComponent.h"
#include "EntityManager.h"
#include "MathUtil.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include "LocationComponent.h"
#include "SpriteComponent.h"
#include "CollisionComponent.h"
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/RenderStates.hpp>
namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& entityManager = scene->GetEntityManager();
        auto& spriteManager = scene->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();

        auto& sprites = entityManager.template GetComponentStorage<SpriteComponent>();
                sf::VertexArray vertices(sf::PrimitiveType::Triangles);
        for (size_t i = 0; i < sprites.mStorage.size(); i++) {
            EntityID id = sprites.mOwners[i];

            if (!entityManager.IsValidEntity(id)) continue;

            auto& component = sprites.mStorage[i];

            // Update optional sprite animation
            if (component.animated &&
                entityManager.template HasComponent<MovementComponent>(id) &&
                entityManager.template HasComponent<CollisionComponent>(id)) {

                auto& movement =
                    entityManager.template GetComponent<MovementComponent>(id);
                auto& collision =
                    entityManager.template GetComponent<CollisionComponent>(id);

                if (!collision.onGround) {
                    // Jumping or falling
                    component.textureID = component.jumpSpriteID;
                    component.animationTimer = 0;
                }
                else if (std::abs(movement.velocity.x) > 10.0f) {
                    // Walking
                    component.animationTimer++;

                    if ((component.animationTimer / 9) % 2 == 0) {
                        component.textureID = component.walkSpriteID1;
                    }
                    else {
                        component.textureID = component.walkSpriteID2;
                    }
                }
                else {
                    // Idle
                    component.textureID = component.idleSpriteID;
                    component.animationTimer = 0;
                }
            }

            Rect bounds = component.bounds;


            if (entityManager.template HasComponent<LocationComponent>(id)) {
                auto& location = entityManager.template GetComponent<LocationComponent>(id);
                bounds.topLeft.x += location.loc.x;
                bounds.topLeft.y += location.loc.y;
            }

            if (component.worldSpace) {
                bounds = windowManager.WorldToWindow(bounds);
            }

            sf::Sprite& sprite = spriteManager.GetSprite(component.textureID);
            sf::IntRect textureRect = sprite.getTextureRect();

            if (textureRect.size.x == 0 || textureRect.size.y == 0) continue;

            float left = bounds.topLeft.x;
            float top = bounds.topLeft.y;
            float right = left + bounds.width;
            float bottom = top + bounds.height;

            float textureLeft = static_cast<float>(textureRect.position.x);
            float textureTop = static_cast<float>(textureRect.position.y);
            float textureRight = textureLeft + textureRect.size.x;
            float textureBottom = textureTop + textureRect.size.y;

            sf::Vertex topLeft{{left, top}, sf::Color::White, {textureLeft, textureTop}};
            sf::Vertex topRight{{right, top}, sf::Color::White, {textureRight, textureTop}};
            sf::Vertex bottomLeft{{left, bottom}, sf::Color::White, {textureLeft, textureBottom}};
            sf::Vertex bottomRight{{right, bottom}, sf::Color::White, {textureRight, textureBottom}};

            vertices.append(topLeft);
            vertices.append(topRight);
            vertices.append(bottomLeft);

            vertices.append(topRight);
            vertices.append(bottomRight);
            vertices.append(bottomLeft);
        }

        if (vertices.getVertexCount() > 0) {
            sf::RenderStates states;
            states.texture = &spriteManager.GetTexture();
            windowManager.GetWindow()->draw(vertices, states);
        }

        return kContinue;
    }
};

}  // namespace ECSEngine
