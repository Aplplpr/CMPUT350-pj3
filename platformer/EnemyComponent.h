#pragma once

namespace ECSEngine {

struct EnemyComponent {
    float moveSpeed = 100.0f;
    float detectionRange = 320.0f;

    int contactDamage = 1;
    int ammoDrop = 4;
};

}  // namespace ECSEngine