#pragma once

namespace ECSEngine {

struct HealthComponent {
    int maxHealth = 3;
    int health = maxHealth;

    int invincibleFrames = 0;
    int damageCooldownFrames = 60;

    bool dead = false;
};

}  // namespace ECSEngine