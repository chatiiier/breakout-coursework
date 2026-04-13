#include "ParticleSystem.h"
#include <algorithm>
#include <cstdlib>

ParticleSystem::ParticleSystem() = default;

void ParticleSystem::Update(float deltaTime) {
    for (auto& particle : particles) {
        particle.Update(deltaTime);
    }

    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& particle) {
                return !particle.IsActive();
            }),
        particles.end()
    );
}

void ParticleSystem::Draw() const {
    for (const auto& particle : particles) {
        particle.Draw();
    }
}

void ParticleSystem::Clear() {
    particles.clear();
}

void ParticleSystem::EmitBrickBreak(const Rectangle& brickRect, Color color) {
    Vector2 center = {
        brickRect.x + brickRect.width / 2.0f,
        brickRect.y + brickRect.height / 2.0f
    };

    for (int i = 0; i < 14; i++) {
        Vector2 pos = {
            center.x + (float)(rand() % (int)brickRect.width) - brickRect.width / 2.0f,
            center.y + (float)(rand() % (int)brickRect.height) - brickRect.height / 2.0f
        };

        Vector2 vel = {
            (float)(rand() % 241 - 120),
            (float)(rand() % 241 - 140)
        };

        float life = 0.35f + (float)(rand() % 30) / 100.0f;
        float size = 2.0f + (float)(rand() % 30) / 10.0f;

        particles.emplace_back(pos, vel, life, size, color);
    }
}

void ParticleSystem::EmitPowerUpGlow(const Rectangle& powerUpRect, Color color) {
    Vector2 center = {
        powerUpRect.x + powerUpRect.width / 2.0f,
        powerUpRect.y + powerUpRect.height / 2.0f
    };

    for (int i = 0; i < 2; i++) {
        Vector2 pos = {
            center.x + (float)(rand() % 31 - 15),
            center.y + (float)(rand() % 31 - 15)
        };

        Vector2 vel = {
            (float)(rand() % 61 - 30),
            (float)(rand() % 61 - 30)
        };

        float life = 0.20f + (float)(rand() % 20) / 100.0f;
        float size = 1.5f + (float)(rand() % 10) / 10.0f;

        particles.emplace_back(pos, vel, life, size, color);
    }
}