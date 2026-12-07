#pragma once

#include <bitset>
#include <unordered_map>
#include <string>
#include <vector>

#include "MathUtil.h"
#include "SpriteManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {
    
enum class AnimationState {
    Idle,
    Walk,
    Attack,
    Death
};

enum class FacingDirection {
    Down,
    Right,
    Up,
    Left
};

// Animation frames for a single direction.
struct DirectionAnimation {
    SpriteID idle = 0;

    std::vector<SpriteID> walk;
    std::vector<SpriteID> attack;
    std::vector<SpriteID> death;
};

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
    // Extended top-down animation.
    bool directionalAnimation = false;

    DirectionAnimation downAnimation;
    DirectionAnimation sideAnimation;
    DirectionAnimation upAnimation;

    FacingDirection facing = FacingDirection::Down;
    AnimationState animationState = AnimationState::Idle;

    int animationFrame = 0;
    int frameTimer = 0;

    int walkFrameDuration = 6;
    int attackFrameDuration = 3;
    int deathFrameDuration = 6;

    bool animationFinished = false;
    bool flipX = false;

private:
};

}  // namespace ECSEngine
