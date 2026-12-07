#pragma once
#include "Scene.h"

#include <bitset>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <vector>
#include <SFML/System/Clock.hpp>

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
        auto& shaderManager = scene->GetShaderManager();
        float time = mClock.getElapsedTime().asSeconds();

        auto& sprites = entityManager.template GetComponentStorage<SpriteComponent>();

        std::vector<size_t> drawOrder;
        drawOrder.reserve(sprites.mStorage.size());

        for (size_t i = 0; i < sprites.mStorage.size(); i++) {
            drawOrder.push_back(i);
        }

        std::stable_sort(drawOrder.begin(), drawOrder.end(), [&sprites](size_t a, size_t b) {
            const auto& first = sprites.mStorage[a];
            const auto& second = sprites.mStorage[b];

            if (first.worldSpace != second.worldSpace) {
                return first.worldSpace;
            }

            return first.layer < second.layer;
        });
                sf::VertexArray vertices(sf::PrimitiveType::Triangles);
        sf::Shader* currentShader = nullptr;

        auto flushBatch = [&]() {
            if (vertices.getVertexCount() == 0) {
                return;
            }

            sf::RenderStates states;
            states.texture = &spriteManager.GetTexture();
            states.shader = currentShader;

            if (currentShader) {
                currentShader->setUniform("texture", sf::Shader::CurrentTexture);
            }

            windowManager.GetWindow()->draw(vertices, states);
            vertices.clear();
        };

        for (size_t i : drawOrder) {
            EntityID id = sprites.mOwners[i];

            if (!entityManager.IsValidEntity(id)) continue;

            auto& component = sprites.mStorage[i];

            // Update optional sprite animation
            if (component.animated && entityManager.template HasComponent<MovementComponent>(id)) {
                auto& movement = entityManager.template GetComponent<MovementComponent>(id);
                bool airborne = false;

                if (!component.topDownAnimation && entityManager.template HasComponent<CollisionComponent>(id)) {
                    auto& collision = entityManager.template GetComponent<CollisionComponent>(id);
                    airborne = !collision.onGround;
                }

                bool moving = std::abs(movement.velocity.x) > 10.f;

                if (component.topDownAnimation) {
                    moving = moving || std::abs(movement.velocity.y) > 10.f;
                }

                if (airborne) {
                    component.textureID = component.jumpSpriteID;
                    component.animationTimer = 0;
                }
                else if (moving) {
                    component.animationTimer++;

                    if ((component.animationTimer / 9) % 2 == 0) {
                        component.textureID = component.walkSpriteID1;
                    }
                    else {
                        component.textureID = component.walkSpriteID2;
                    }
                }
                else {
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
                auto camera = windowManager.GetWorldCenter();
                bounds.topLeft.x += camera.x * (1.f - component.parallaxFactor);
                bounds.topLeft.y += camera.y * (1.f - component.parallaxFactor);
                bounds = windowManager.WorldToWindow(bounds);
            }

            sf::Sprite& sprite = spriteManager.GetSprite(component.textureID);
            sf::IntRect textureRect = sprite.getTextureRect();

            if (textureRect.size.x == 0 || textureRect.size.y == 0) continue;

            std::string shaderName = component.shaderName;

            if (component.flashFrames > 0) {
                shaderName = "flash";
                component.flashFrames--;
            }

            sf::Shader* shader = nullptr;

            if (!shaderName.empty()) {
                shader = shaderManager.GetShader(shaderName);
            }

            if (shader != currentShader) {
                flushBatch();
                currentShader = shader;
            }

            if (shaderName == "glow") {
                shader->setUniform("time", time);
            }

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

            if (component.rotation == 90) {
                topLeft.texCoords = {textureLeft, textureBottom};
                topRight.texCoords = {textureLeft, textureTop};
                bottomLeft.texCoords = {textureRight, textureBottom};
                bottomRight.texCoords = {textureRight, textureTop};
            }
            else if (component.rotation == 180) {
                topLeft.texCoords = {textureRight, textureBottom};
                topRight.texCoords = {textureLeft, textureBottom};
                bottomLeft.texCoords = {textureRight, textureTop};
                bottomRight.texCoords = {textureLeft, textureTop};
            }
            else if (component.rotation == 270) {
                topLeft.texCoords = {textureRight, textureTop};
                topRight.texCoords = {textureRight, textureBottom};
                bottomLeft.texCoords = {textureLeft, textureTop};
                bottomRight.texCoords = {textureLeft, textureBottom};
            }

            vertices.append(topLeft);
            vertices.append(topRight);
            vertices.append(bottomLeft);

            vertices.append(topRight);
            vertices.append(bottomRight);
            vertices.append(bottomLeft);
        }

        flushBatch();

        return kContinue;
    }
private:
    sf::Clock mClock;
};

}  // namespace ECSEngine
