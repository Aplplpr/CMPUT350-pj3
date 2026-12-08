#pragma once

#include "MathUtil.h"

namespace ECSEngine {

struct BulletComponent {
    Point2D direction;
    Point2D previousPosition;
    int lifeFrames = 120;
};

}  // namespace ECSEngine