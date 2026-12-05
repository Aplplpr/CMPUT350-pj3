#pragma once

#include <cmath>
#include <SFML/Graphics/VertexArray.hpp>
#include "WindowManager.h"

namespace ECSEngine {

class ParallaxLayers {
public:
    void Draw(WindowManager& windowManager) {
        auto camera = windowManager.GetWorldCenter();
        auto screen = windowManager.GetLogicalSize();

        if (!mStarted) {
            mOrigin = camera;
            mStarted = true;
        }

        float factors[] = {0.2f, 0.5f, 0.8f};
        float spacing[] = {196.f, 148.f, 104.f};
        float sizes[] = {1.5f, 2.5f, 3.5f};
        sf::Color colors[] = {sf::Color(100, 170, 230, 85), sf::Color(170, 210, 230, 100), sf::Color(245, 220, 150, 115)};
        float scale = windowManager.GetWorldScale();
        sf::VertexArray vertices(sf::PrimitiveType::Triangles);

        for (int layer = 0; layer < 3; layer++) {
            float offsetX = std::fmod((camera.x - mOrigin.x) * factors[layer] / scale, spacing[layer]);
            float offsetY = std::fmod((camera.y - mOrigin.y) * factors[layer] / scale, spacing[layer]);
            int columns = static_cast<int>(screen.x / spacing[layer]) + 3;
            int rows = static_cast<int>(screen.y / spacing[layer]) + 3;

            for (int row = -1; row < rows; row++) {
                for (int col = -1; col < columns; col++) {
                    float left = col * spacing[layer] - offsetX;
                    float top = row * spacing[layer] - offsetY;
                    float right = left + sizes[layer];
                    float bottom = top + sizes[layer];
                    sf::Color color = colors[layer];
                    vertices.append(sf::Vertex{{left, top}, color});
                    vertices.append(sf::Vertex{{right, top}, color});
                    vertices.append(sf::Vertex{{left, bottom}, color});
                    vertices.append(sf::Vertex{{right, top}, color});
                    vertices.append(sf::Vertex{{right, bottom}, color});
                    vertices.append(sf::Vertex{{left, bottom}, color});
                }
            }
        }

        windowManager.GetWindow()->draw(vertices);
    }

private:
    Point2D mOrigin;
    bool mStarted = false;
};

}
