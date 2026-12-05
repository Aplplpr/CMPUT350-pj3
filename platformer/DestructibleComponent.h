#pragma once

#include "SpriteComponent.h"
#include "CollisionComponent.h"

namespace ECSEngine {

struct DestructibleComponent {
    SpriteComponent originalSprite;
    CollisionComponent originalCollision;
};

}  // namespace ECSEngine