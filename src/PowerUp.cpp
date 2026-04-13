#include "PowerUp.h"

PowerUp::PowerUp()
    : type(PowerUpType::ExpandPaddle),
      position{0.0f, 0.0f},
      width(24.0f),
      height(24.0f),
      fallSpeed(150.0f),
      active(false),
      collected(false) {
}

PowerUp::PowerUp(PowerUpType type, Vector2 position)
    : type(type),
      position(position),
      width(24.0f),
      height(24.0f),
      fallSpeed(150.0f),
      active(true),
      collected(false) {
}

void PowerUp::Update(float deltaTime) {
    if (!active || collected) {
        return;
    }

    position.y += fallSpeed * deltaTime;
}

void PowerUp::Draw() const {
    if (!active || collected) {
        return;
    }

    Color color = GREEN;

    switch (type) {
        case PowerUpType::ExpandPaddle:
            color = GREEN;
            break;
        case PowerUpType::SlowBall:
            color = BLUE;
            break;
        case PowerUpType::MultiBall:
            color = ORANGE;
            break;
    }

    DrawRectangleV(position, {width, height}, color);
    DrawRectangleLinesEx(GetRect(), 2.0f, WHITE);
}

Rectangle PowerUp::GetRect() const {
    return Rectangle{position.x, position.y, width, height};
}

bool PowerUp::IsActive() const {
    return active;
}

bool PowerUp::IsCollected() const {
    return collected;
}

bool PowerUp::IsOffScreen(int screenHeight) const {
    return position.y > screenHeight;
}

void PowerUp::Collect() {
    collected = true;
    active = false;
}

PowerUpType PowerUp::GetType() const {
    return type;
}

Vector2 PowerUp::GetPosition() const {
    return position;
}