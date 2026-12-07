#pragma once

namespace ECSEngine {

struct GoalComponent {
    bool occupied = false;
    int group = 0;
};

}  // namespace ECSEngine