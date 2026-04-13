#pragma once

#include "raylib.h"

enum class PowerUpType {
    ExpandPaddle,
    SlowBall,
    MultiBall
};

class PowerUp {
public:
    PowerUp();
    PowerUp(PowerUpType type, Vector2 position);

    void Update(float deltaTime);
    void Draw() const;

    Rectangle GetRect() const;
    bool IsActive() const;
    bool IsCollected() const;
    bool IsOffScreen(int screenHeight) const;

    void Collect();

    PowerUpType GetType() const;
    Vector2 GetPosition() const;

private:
    PowerUpType type;
    Vector2 position;
    float width;
    float height;
    float fallSpeed;
    bool active;
    bool collected;
};