#include "Ball.h"
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <ctime>

namespace {
    constexpr float kPi = 3.1415926f;

    float VecLength(Vector2 v) {
        return std::sqrt(v.x * v.x + v.y * v.y);
    }

    Vector2 NormalizeToSpeed(Vector2 v, float targetSpeed) {
        float len = VecLength(v);
        if (len < 0.0001f) {
            return {0.0f, -targetSpeed};
        }
        return {v.x / len * targetSpeed, v.y / len * targetSpeed};
    }

    void EnforceMinVertical(Vector2& v, float targetSpeed, float minVerticalRatio = 0.35f) {
        v = NormalizeToSpeed(v, targetSpeed);

        float minVy = targetSpeed * minVerticalRatio;
        if (std::fabs(v.y) < minVy) {
            float signY = (v.y < 0.0f) ? -1.0f : 1.0f;
            v.y = signY * minVy;

            float remain = std::sqrt(std::max(0.0f, targetSpeed * targetSpeed - v.y * v.y));
            float signX = (v.x < 0.0f) ? -1.0f : 1.0f;
            if (std::fabs(v.x) < 0.001f) {
                signX = (rand() % 2 == 0) ? -1.0f : 1.0f;
            }
            v.x = signX * remain;
        }
    }
}

Ball::Ball(Vector2 pos, Vector2 sp, float r) {
    position = pos;
    speed = sp;
    radius = r;
    gravity = 0.0f;
    maxSpeed = 8.5f;
    bounceForce = 0.0f;
    launched = false;
    launchCooldown = 0.0f;

    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(nullptr));
        seeded = true;
    }
}

void Ball::Move() {
    if (!launched) return;
    position.x += speed.x;
    position.y += speed.y;
}

void Ball::Draw() {
    DrawCircleGradient((int)position.x, (int)position.y, radius + 3, Fade(ORANGE, 0.3f), RED);
    DrawCircleV(position, radius, RED);

    if (launched) {
        Vector2 endPos = { position.x + speed.x * 2.0f, position.y + speed.y * 2.0f };
        DrawLineEx(position, endPos, 2.0f, YELLOW);
    } else {
        if ((int)(GetTime() * 2) % 2 == 0) {
            DrawText("PRESS SPACE", (int)position.x - 55, (int)position.y - 30, 16, YELLOW);
        }
    }
}

void Ball::Launch(float paddleX, float paddleWidth, float paddleY, bool launchUp) {
    if (launched) return;

    float angleDeg = 60.0f + (float)(rand() % 61);
    float angleRad = angleDeg * kPi / 180.0f;

    speed.x = maxSpeed * std::cos(angleRad);
    
    if (launchUp) {
        speed.y = -std::fabs(maxSpeed * std::sin(angleRad));
    } else {
        speed.y = std::fabs(maxSpeed * std::sin(angleRad));
    }
    
    EnforceMinVertical(speed, maxSpeed, 0.45f);

    launched = true;
    position.x = paddleX;
    position.y = paddleY - (launchUp ? 1 : -1) * (radius + 5);
}

void Ball::ResetToPaddle(float paddleX, float paddleY) {
    position.x = paddleX;
    position.y = paddleY - radius - 5;
    speed = {0.0f, 0.0f};
    launched = false;
}

void Ball::Reset(Vector2 pos, Vector2 sp) {
    position = pos;
    speed = sp;
}

void Ball::AddBounceForce(float force) {
    speed.y -= force;
}

void Ball::SetLaunched(bool value) {
    launched = value;
}

void Ball::ApplyGravity() {
    if (!launched) return;
}

void Ball::BounceEdge(int screenWidth, int screenHeight, bool bounceTop) {
    if (!launched) return;

    float currentSpeed = VecLength(speed);
    if (currentSpeed < 0.01f) currentSpeed = maxSpeed;

    if (position.x - radius <= 5) {
        position.x = radius + 5;
        speed.x = std::fabs(speed.x);
        speed = NormalizeToSpeed(speed, currentSpeed);
    }

    if (position.x + radius >= screenWidth - 5) {
        position.x = screenWidth - radius - 5;
        speed.x = -std::fabs(speed.x);
        speed = NormalizeToSpeed(speed, currentSpeed);
    }

    if (position.y - radius <= 5) {
        if (bounceTop) {
            position.y = radius + 5;
            speed.y = std::fabs(speed.y);
            EnforceMinVertical(speed, currentSpeed, 0.30f);
        }
    }
}

void Ball::BouncePaddle(Rectangle paddleRect) {
    if (!launched) return;
    if (speed.y <= 0) return;

    if (CheckCollisionCircleRec(position, radius, paddleRect)) {
        float currentSpeed = VecLength(speed);
        if (currentSpeed < 0.01f) currentSpeed = maxSpeed;

        float hitPoint = (position.x - (paddleRect.x + paddleRect.width / 2.0f)) / (paddleRect.width / 2.0f);
        hitPoint = std::clamp(hitPoint, -1.0f, 1.0f);

        float maxBounceAngle = 65.0f * kPi / 180.0f;
        float angle = hitPoint * maxBounceAngle;

        speed.x = currentSpeed * std::sin(angle);
        speed.y = -currentSpeed * std::cos(angle);

        EnforceMinVertical(speed, currentSpeed, 0.35f);
        position.y = paddleRect.y - radius - 1.0f;
    }
}

bool Ball::CheckBrickCollision(Rectangle brickRect) {
    if (!launched) return false;

    float closestX = std::max(brickRect.x, std::min(position.x, brickRect.x + brickRect.width));
    float closestY = std::max(brickRect.y, std::min(position.y, brickRect.y + brickRect.height));

    float distX = position.x - closestX;
    float distY = position.y - closestY;

    if (distX * distX + distY * distY >= radius * radius) {
        return false;
    }

    float currentSpeed = VecLength(speed);
    if (currentSpeed < 0.01f) currentSpeed = maxSpeed;

    float overlapLeft = (position.x + radius) - brickRect.x;
    float overlapRight = (brickRect.x + brickRect.width) - (position.x - radius);
    float overlapTop = (position.y + radius) - brickRect.y;
    float overlapBottom = (brickRect.y + brickRect.height) - (position.y - radius);

    float minOverlapX = std::min(overlapLeft, overlapRight);
    float minOverlapY = std::min(overlapTop, overlapBottom);

    if (minOverlapX < minOverlapY) {
        speed.x = -speed.x;
        if (overlapLeft < overlapRight) {
            position.x = brickRect.x - radius - 1.0f;
        } else {
            position.x = brickRect.x + brickRect.width + radius + 1.0f;
        }
        speed = NormalizeToSpeed(speed, currentSpeed);
    } else {
        speed.y = -speed.y;
        if (overlapTop < overlapBottom) {
            position.y = brickRect.y - radius - 1.0f;
        } else {
            position.y = brickRect.y + brickRect.height + radius + 1.0f;
        }
        EnforceMinVertical(speed, currentSpeed, 0.30f);
    }

    return true;
}