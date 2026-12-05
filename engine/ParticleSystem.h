#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <random>
#include <cstdint>
#include <SFML/Graphics/Vertex.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include "ParticleEmitter.h"
#include "SceneView.h"

namespace ECSEngine {

template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    explicit ParticleSystem(float deltaTime = 1.f / 60.f)
        : mDeltaTime(deltaTime) {}

    void Clear() {
        mParticles.clear();
    }

    const std::string& GetName() const override {
        static const std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto bursts = scene->GetParticleEmitter().TakeBursts();

        for (const auto& burst : bursts) {
            for (unsigned int i = 0; i < burst.count; i++) {
                float angle = mAngle(mRandom);
                float speed = mSpeed(mRandom);

                Particle particle;
                particle.position = burst.position;
                particle.velocity = Point2D(std::cos(angle) * speed, std::sin(angle) * speed);
                particle.color = burst.color;
                particle.lifetime = mLifetime(mRandom);
                particle.size = mSize(mRandom);

                mParticles.push_back(particle);
            }
        }

        for (auto& particle : mParticles) {
            particle.age += mDeltaTime;
            particle.velocity.y += 180.f * mDeltaTime;
            particle.position.x += particle.velocity.x * mDeltaTime;
            particle.position.y += particle.velocity.y * mDeltaTime;
        }

        mParticles.erase(std::remove_if(mParticles.begin(), mParticles.end(), [](const Particle& particle) {
            return particle.age >= particle.lifetime;
        }), mParticles.end());

        auto& windowManager = scene->GetWindowManager();
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        for (const auto& particle : mParticles) {
            float halfSize = particle.size / 2.f;
            Rect bounds{{particle.position.x - halfSize, particle.position.y - halfSize}, particle.size, particle.size};
            bounds = windowManager.WorldToWindow(bounds);

            sf::Color color = particle.color;
            color.a = static_cast<std::uint8_t>(color.a * (1.f - particle.age / particle.lifetime));

            float left = bounds.topLeft.x;
            float top = bounds.topLeft.y;
            float right = left + bounds.width;
            float bottom = top + bounds.height;

            sf::Vertex topLeft{{left, top}, color};
            sf::Vertex topRight{{right, top}, color};
            sf::Vertex bottomLeft{{left, bottom}, color};
            sf::Vertex bottomRight{{right, bottom}, color};

            vertices.append(topLeft);
            vertices.append(topRight);
            vertices.append(bottomLeft);

            vertices.append(topRight);
            vertices.append(bottomRight);
            vertices.append(bottomLeft);
        }

        if (vertices.getVertexCount() > 0) {
            windowManager.GetWindow()->draw(vertices);
        }

        return kContinue;
    }

private:
    struct Particle {
        Point2D position;
        Point2D velocity;
        sf::Color color;
        float lifetime = 0.5f;
        float age = 0.f;
        float size = 3.f;
    };

    float mDeltaTime;
    std::vector<Particle> mParticles;
    std::mt19937 mRandom{std::random_device{}()};
    std::uniform_real_distribution<float> mAngle{0.f, 6.2831853f};
    std::uniform_real_distribution<float> mSpeed{60.f, 180.f};
    std::uniform_real_distribution<float> mLifetime{0.25f, 0.65f};
    std::uniform_real_distribution<float> mSize{2.f, 5.f};
};

}
