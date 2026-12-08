#pragma once

#include <iostream>
#include <string>
#include <SFML/Graphics.hpp>

namespace ECSEngine {

class UIRenderer {
public:
    explicit UIRenderer(const std::string& fontPath) {
        mFontLoaded = mFont.openFromFile(fontPath);

        if (!mFontLoaded) {
            std::cerr << "Failed to load font: "
                      << fontPath << "\n";
        }
        else {
            mFont.setSmooth(false);
        }
    }

    // Draw text in screen space.
    void DrawText(sf::RenderWindow& window,
                  const std::string& content,
                  float x, float y,
                  unsigned int size,
                  sf::Color color = sf::Color::White) {

        if (!mFontLoaded) {
            return;
        }

        sf::Text text(mFont, content, size);
        text.setPosition({x, y});
        text.setFillColor(color);

        window.draw(text);
    }

    // Draw a rectangular UI panel.
    void DrawPanel(sf::RenderWindow& window,
                   float x, float y,
                   float width, float height,
                   sf::Color color = sf::Color(20, 20, 25, 220)) {

        sf::RectangleShape panel({width, height});
        panel.setPosition({x, y});
        panel.setFillColor(color);

        window.draw(panel);
    }

    // Draw a UI panel with a thin border.
    void DrawBorderedPanel(sf::RenderWindow& window,
                        float x, float y,
                        float width, float height) {

        sf::RectangleShape panel({width, height});

        panel.setPosition({x, y});
        panel.setFillColor(sf::Color(20, 20, 25, 235));
        panel.setOutlineColor(sf::Color(110, 120, 140));
        panel.setOutlineThickness(-2.0f);

        window.draw(panel);
    }

    // Draw a sprite in screen space.
    void DrawIcon(sf::RenderWindow& window,
                const sf::Sprite& source,
                float x, float y,
                float width, float height,
                sf::Color color = sf::Color::White) {

        sf::Sprite icon = source;

        auto rect = icon.getTextureRect();

        icon.setOrigin({0.0f, 0.0f});
        icon.setPosition({x, y});
        icon.setRotation(sf::degrees(0.0f));

        icon.setScale({
            width / rect.size.x,
            height / rect.size.y
        });

        icon.setColor(color);

        window.draw(icon);
    }

    // Draw text centered around the given position.
    void DrawCenteredText(sf::RenderWindow& window,
                        const std::string& content,
                        float centerX, float centerY,
                        unsigned int size,
                        sf::Color color = sf::Color::White) {

        if (!mFontLoaded) {
            return;
        }

        sf::Text text(mFont, content, size);

        auto bounds = text.getLocalBounds();

        text.setOrigin({
            bounds.position.x + bounds.size.x / 2.0f,
            bounds.position.y + bounds.size.y / 2.0f
        });

        text.setPosition({centerX, centerY});
        text.setFillColor(color);

        window.draw(text);
    }

    // Draw text aligned to the right edge.
    void DrawRightAlignedText(sf::RenderWindow& window,
                            const std::string& content,
                            float rightX, float y,
                            unsigned int size,
                            sf::Color color = sf::Color::White) {

        if (!mFontLoaded) {
            return;
        }

        sf::Text text(mFont, content, size);

        auto bounds = text.getLocalBounds();

        text.setOrigin({
            bounds.position.x + bounds.size.x,
            0.0f
        });

        text.setPosition({rightX, y});
        text.setFillColor(color);

        window.draw(text);
    }

    // Draw a selectable menu button.
    void DrawButton(sf::RenderWindow& window,
                    const std::string& text,
                    float centerX, float centerY,
                    bool selected) {

        float buttonWidth = 320.0f;
        float buttonHeight = 64.0f;

        float x = centerX - buttonWidth / 2.0f;
        float y = centerY - buttonHeight / 2.0f;

        DrawBorderedPanel(window, x, y, buttonWidth, buttonHeight);

        if (selected) {
            DrawPanel(
                window,
                x + 4.0f, y + 4.0f,
                buttonWidth - 8.0f,
                buttonHeight - 8.0f,
                sf::Color(65, 74, 94)
            );
        }

        sf::Color textColor = selected
            ? sf::Color::White
            : sf::Color(190, 200, 220);

        DrawCenteredText(
            window, text,
            centerX, centerY,
            32, textColor
        );
    }

private:
    sf::Font mFont;
    bool mFontLoaded = false;
};

}  // namespace ECSEngine