#pragma once

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

struct ExitComponent {
    bool unlocked = false;
    bool completed = false;
    bool finalExit = true;
    int group = -1;

    SpriteID lockedSpriteID = 0;
    SpriteID unlockedSpriteID = 0;

    Rect collisionBox{};
};

}  // namespace ECSEngine