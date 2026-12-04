#pragma once

#include <unordered_map>
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics/Image.hpp>
#include "MathUtil.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

class SpriteManager {
public:
    SpriteManager();
    ~SpriteManager() = default;
    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
    sf::Texture& GetTexture() { return mTexture; }

private:
    sf::Texture mTexture;
    std::unordered_map<std::string, sf::Image> mSourceImages;
    std::unordered_map<std::string, SpriteID> mSpriteMap;
    std::vector<std::unique_ptr<sf::Sprite>> mSprites;
    unsigned int mNextX = 0;
    unsigned int mNextY = 0;
    unsigned int mRowHeight = 0;
};

}  // namespace ECSEngine
