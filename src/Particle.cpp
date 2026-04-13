#include "Particle.h"

Particle::Particle()
    : position{0.0f, 0.0f},
      velocity{0.0f, 0.0f},
      life(0.0f),
      maxLife(0.0f),
      size(0.0f),
      color(WHITE),
      active(false) {
}

Particle::Particle(Vector2 position, Vector2 velocity, float life, float size, Color color)
    : position(position),
      velocity(velocity),
      life(life),
      maxLife(life),
      size(size),
      color(color),
      active(true) {
}

void Particle::Update(float deltaTime) {
    if (!active) return;

    position.x += velocity.x * deltaTime;
    position.y += velocity.y * deltaTime;

    velocity.x *= 0.98f;
    velocity.y *= 0.98f;

    life -= deltaTime;
    if (life <= 0.0f) {
        life = 0.0f;
        active = false;
    }
}

void Particle::Draw() const {
    if (!active || maxLife <= 0.0f) return;

    float alpha = life / maxLife;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    float drawSize = size * (0.7f + 0.3f * alpha);
    DrawCircleV(position, drawSize, Fade(color, alpha));
}

bool Particle::IsActive() const {
    return active;
}