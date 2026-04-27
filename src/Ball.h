#ifndef BALL_H
#define BALL_H

#include "raylib.h"

class Ball {
private:
    Vector2 position;
    Vector2 speed;
    float radius;
    float gravity;
    float maxSpeed;
    float bounceForce;
    bool launched;
    float launchCooldown;

public:
    Ball(Vector2 pos, Vector2 sp, float r);

    void Move();
    void Draw();
    void ApplyGravity();
    // Pong 模式需要允许球从上边界穿出（不反弹），因此提供 bounceTop 开关
    void BounceEdge(int screenWidth, int screenHeight, bool bounceTop = true);
    void BouncePaddle(Rectangle paddleRect);
    bool CheckBrickCollision(Rectangle brickRect);

    // launchUp=true: 向上发射；launchUp=false: 向下发射（用于上下对抗 Pong）
    void Launch(float paddleX, float paddleWidth, float paddleY = 550.0f, bool launchUp = true);
    void ResetToPaddle(float paddleX, float paddleY);
    void Reset(Vector2 pos, Vector2 sp);
    void AddBounceForce(float force);

    Vector2 GetPosition() { return position; }
    float GetRadius() { return radius; }
    Vector2 GetSpeed() { return speed; }
    void SetSpeed(Vector2 sp) { speed = sp; }
    bool IsLaunched() { return launched; }
    void SetLaunched(bool value);
};

#endif