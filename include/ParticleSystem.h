#pragma once

#include <vector>
#include "raylib.h"
#include "Particle.h"

class ParticleSystem {
public:
    ParticleSystem();

    void Update(float deltaTime);
    void Draw() const;
    void Clear();

    void EmitBrickBreak(const Rectangle& brickRect, Color color);
    void EmitPowerUpGlow(const Rectangle& powerUpRect, Color color);

private:
    std::vector<Particle> particles;
};