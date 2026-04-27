#include "Paddle.h"

Paddle::Paddle(float x, float y, float width, float height) {
    rect = { x, y, width, height };
    screenWidth = 800;
}

void Paddle::MoveLeft(float speed) {
    rect.x -= speed;
    if (rect.x < 5) rect.x = 5;
}

void Paddle::MoveRight(float speed) {
    rect.x += speed;
    if (rect.x + rect.width > screenWidth - 5) {
        rect.x = screenWidth - rect.width - 5;
    }
}

void Paddle::Draw() const {
    DrawRectangleRec(rect, BLUE);
    DrawRectangleLinesEx(rect, 2, SKYBLUE);
}

Rectangle Paddle::GetRect() const {
    return rect;
}

void Paddle::SetWidth(float width) {
    float centerX = rect.x + rect.width / 2.0f;
    rect.width = width;
    rect.x = centerX - rect.width / 2.0f;

    if (rect.x < 5) rect.x = 5;
    if (rect.x + rect.width > screenWidth - 5) {
        rect.x = screenWidth - rect.width - 5;
    }
}

float Paddle::GetWidth() const {
    return rect.width;
}

void Paddle::SetScreenWidth(int width) {
    screenWidth = width;
}

void Paddle::SetX(float x) {
    rect.x = x;
    if (rect.x < 5) rect.x = 5;
    if (rect.x + rect.width > screenWidth - 5) {
        rect.x = screenWidth - rect.width - 5;
    }
}

void Paddle::SetY(float y) {
    rect.y = y;
}
