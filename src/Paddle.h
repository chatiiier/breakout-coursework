#pragma once

#include "raylib.h"

class Paddle {
private:
    Rectangle rect;
    int screenWidth;

public:
    Paddle(float x, float y, float width, float height);

    void MoveLeft(float speed);
    void MoveRight(float speed);
    void Draw() const;

    Rectangle GetRect() const;
    void SetWidth(float width);
    float GetWidth() const;
    void SetScreenWidth(int width);
    void SetX(float x);
    void SetY(float y);
};
