#pragma once

#include <bitset>
#include <unordered_map>
#include <string>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

// The sprite rectangle is relative to the entity location in the world
// This is only defined if an entity also has a LocationComponent.
class SpriteComponent {
public:
    SpriteID textureID;
    Rect bounds;
    bool worldSpace;  // If false, this sprite is drawn in screen space instead of world space
    int layer = 0;
    std::string shaderName;
    int flashFrames = 0;
    float parallaxFactor = 1.f;
    
    int rotation = 0;
    
    bool animated = false;
    bool topDownAnimation = false;
    SpriteID idleSpriteID = 0;
    SpriteID walkSpriteID1 = 0;
    SpriteID walkSpriteID2 = 0;
    SpriteID jumpSpriteID = 0;

    int animationTimer = 0;
private:
};

}  // namespace ECSEngine
