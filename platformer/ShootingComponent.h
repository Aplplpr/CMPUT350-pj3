#pragma once

namespace ECSEngine {

struct ShootingComponent {
    int ammo = 20;
    int cooldown = 0;
    int cooldownFrames = 15;
};

}  // namespace ECSEngine