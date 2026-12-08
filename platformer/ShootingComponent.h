#pragma once

namespace ECSEngine {

struct ShootingComponent {
    int initialAmmo = 20;
    int ammo = initialAmmo;
    int cooldown = 0;
    int cooldownFrames = 15;
};

}  // namespace ECSEngine