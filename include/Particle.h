#pragma once

#include "raylib.h"

class Particle {
public:
    Particle();
    Particle(Vector2 position, Vector2 velocity, float life, float size, Color color);

    void Update(float deltaTime);
    void Draw() const;
    bool IsActive() const;

private:
    Vector2 position;
    Vector2 velocity;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
};