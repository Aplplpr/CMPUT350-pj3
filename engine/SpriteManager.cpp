#include "SpriteManager.h"
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>
namespace ECSEngine {
SpriteManager::SpriteManager() {
    sf::Image image({2048, 2048}, sf::Color::Transparent);

    if (!mTexture.loadFromImage(image)) {
        throw std::runtime_error("Failed to create sprite atlas");
    }

    mTexture.setSmooth(false);
}
SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    double values[] = {sourceRect.topLeft.x, sourceRect.topLeft.y, sourceRect.width, sourceRect.height};

    for (double value : values) {
        if (!std::isfinite(value) || value < 0 || value > std::numeric_limits<int>::max() || std::floor(value) != value) {
            throw std::invalid_argument("Sprite rectangle must contain non-negative integer pixels");
        }
    }

    int x = static_cast<int>(sourceRect.topLeft.x);
    int y = static_cast<int>(sourceRect.topLeft.y);
    int width = static_cast<int>(sourceRect.width);
    int height = static_cast<int>(sourceRect.height);

    if (width == 0 || height == 0) {
        throw std::invalid_argument("Sprite size must be positive");
    }

    std::string key = texturePath + "|" + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(width) + "," + std::to_string(height);
    auto registered = mSpriteMap.find(key);

    if (registered != mSpriteMap.end()) {
        return registered->second;
    }

    auto source = mSourceImages.find(texturePath);

    if (source == mSourceImages.end()) {
        sf::Image image;

        if (!image.loadFromFile(texturePath)) {
            throw std::runtime_error("Failed to load image: " + texturePath);
        }

        source = mSourceImages.emplace(texturePath, std::move(image)).first;
    }

    auto sourceSize = source->second.getSize();

    if (static_cast<double>(x) + width > sourceSize.x || static_cast<double>(y) + height > sourceSize.y) {
        throw std::out_of_range("Sprite rectangle is outside source image");
    }

    unsigned int spriteWidth = static_cast<unsigned int>(width);
    unsigned int spriteHeight = static_cast<unsigned int>(height);
    auto atlasSize = mTexture.getSize();

    if (spriteWidth > atlasSize.x || spriteHeight > atlasSize.y) {
        throw std::runtime_error("Sprite is larger than atlas");
    }

    unsigned int nextX = mNextX;
    unsigned int nextY = mNextY;
    unsigned int rowHeight = mRowHeight;

    if (nextX > atlasSize.x - spriteWidth) {
        nextX = 0;
        nextY += rowHeight;
        rowHeight = 0;
    }

    if (nextY > atlasSize.y - spriteHeight) {
        throw std::runtime_error("Sprite atlas is full");
    }

    sf::IntRect sourceArea({x, y}, {width, height});
    sf::Image cropped({spriteWidth, spriteHeight}, sf::Color::Transparent);

    if (!cropped.copy(source->second, {0, 0}, sourceArea)) {
        throw std::runtime_error("Failed to copy sprite pixels");
    }

    mTexture.update(cropped, {nextX, nextY});

    sf::IntRect atlasArea({static_cast<int>(nextX), static_cast<int>(nextY)}, {width, height});
    auto sprite = std::make_unique<sf::Sprite>(mTexture, atlasArea);

    SpriteID id = mSprites.size();
    mSprites.push_back(std::move(sprite));
    mSpriteMap.emplace(key, id);

    mNextX = nextX + spriteWidth;
    mNextY = nextY;
    mRowHeight = std::max(rowHeight, spriteHeight);

    return id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) {
    if (id >= mSprites.size()) {
        throw std::out_of_range("Invalid SpriteID");
    }

    return *mSprites[id];
}

}  // namespace ECSEngine
