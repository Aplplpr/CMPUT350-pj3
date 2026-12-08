#pragma once

#include <iostream>
#include <string>
#include <SFML/Graphics.hpp>

namespace ECSEngine {

// Provides reusable screen-space drawing functions for HUDs and menus.
// Owns its font and does not retain references to external sprites or windows.
// All drawing functions use the window's active view and do not call display().
class UIRenderer {
public:
    // Loads and owns the font used by this renderer.
    // fontPath specifies the font file location.
    // Text drawing is skipped if the font cannot be loaded.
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

    // Draws text at the given screen-space position.
    // size specifies the character size in pixels.
    // color controls the text's fill color.
    // The window must remain valid during the call.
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

    // Draws a rectangular panel with (x, y) as its top-left corner.
    // width and height specify its screen-space dimensions.
    // The color parameter supports transparency through its alpha value.
    void DrawPanel(sf::RenderWindow& window,
                   float x, float y,
                   float width, float height,
                   sf::Color color = sf::Color(20, 20, 25, 220)) {

        sf::RectangleShape panel({width, height});
        panel.setPosition({x, y});
        panel.setFillColor(color);

        window.draw(panel);
    }

    // Draws a rectangular panel using the standard UI colors
    // and a two-pixel inward border.
    // The border remains within the specified width and height.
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

    // Draws a copy of the source sprite at the specified screen position
    // and dimensions without modifying the original sprite.
    // The source sprite and its texture must remain valid during the call.
    // The texture rectangle must have non-zero dimensions.
    // color applies a tint; white preserves the original texture colors.
    void DrawIcon(sf::RenderWindow& window,
                  const sf::Sprite& source,
                  float x, float y,
                  float width, float height,
                  sf::Color color = sf::Color::White) {

        sf::Sprite icon = source;

        auto rect = icon.getTextureRect();

        // Reset the copied sprite's transform for screen-space rendering.
        icon.setOrigin({0.0f, 0.0f});
        icon.setPosition({x, y});
        icon.setRotation(sf::degrees(0.0f));

        // Calculate scale from the original texture rectangle
        // and the requested display dimensions.
        icon.setScale({
            width / rect.size.x,
            height / rect.size.y
        });

        icon.setColor(color);

        window.draw(icon);
    }

    // Draws text centered horizontally and vertically around
    // the given screen-space position.
    // size specifies the character size in pixels.
    // Skips drawing if the font is unavailable.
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

        // Include the local bounds offset to center the visible text
        // rather than only its nominal origin.
        text.setOrigin({
            bounds.position.x + bounds.size.x / 2.0f,
            bounds.position.y + bounds.size.y / 2.0f
        });

        text.setPosition({centerX, centerY});
        text.setFillColor(color);

        window.draw(text);
    }

    // Draws text with its visible right edge aligned to rightX.
    // Preserves the default vertical text origin at y.
    // Useful for aligning changing values of different lengths.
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

    // Draws a standard menu button centered at the given position.
    // selected controls the background highlight and text color.
    // This function only handles rendering; menu selection and
    // input processing are managed by the calling system.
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
    // The font is owned by this renderer and remains valid
    // throughout its lifetime.
    sf::Font mFont;
    bool mFontLoaded = false;
};

}  // namespace ECSEngine