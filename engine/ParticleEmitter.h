#pragma once

#include <vector>
#include <SFML/Graphics/Color.hpp>
#include "MathUtil.h"

namespace ECSEngine {

struct ParticleBurst {
    Point2D position;
    sf::Color color;
    unsigned int count;
};

class ParticleEmitter {
public:
    void EmitBurst(Point2D position, sf::Color color, unsigned int count = 12) {
        mBursts.push_back({position, color, count});
    }

    std::vector<ParticleBurst> TakeBursts() {
        std::vector<ParticleBurst> bursts;
        bursts.swap(mBursts);
        return bursts;
    }

    void Clear() {
        mBursts.clear();
    }

private:
    std::vector<ParticleBurst> mBursts;
};

}
