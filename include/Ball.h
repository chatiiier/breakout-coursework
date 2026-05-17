#ifndef BALL_H
#define BALL_H

#include "raylib.h"
#include "ResourceManager.h"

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
    
    // Texture-related members
    bool useTexture;
    Texture2D* ballTexture; // Use a pointer to avoid copying the texture

public:
    Ball(Vector2 pos, Vector2 sp, float r);
    ~Ball();

    void Move();
    void Draw(); // Default draw method
    void Draw(ResourceManager& resourceManager); // Overload for texture rendering
    void ApplyGravity();
    void BounceEdge(int screenWidth, int screenHeight);
    void BouncePaddle(Rectangle paddleRect);
    bool CheckBrickCollision(Rectangle brickRect);

    void Launch(float paddleX, float paddleWidth);
    void ResetToPaddle(float paddleX, float paddleY);
    void Reset(Vector2 pos, Vector2 sp);
    void AddBounceForce(float force);

    Vector2 GetPosition() { return position; }
    float GetRadius() { return radius; }
    Vector2 GetSpeed() { return speed; }
    void SetSpeed(Vector2 sp) { speed = sp; }
    bool IsLaunched() { return launched; }
    void SetLaunched(bool value);
    
    // Texture-related methods
    void SetTexture(Texture2D* texture);
    bool HasTexture() const { return useTexture && ballTexture != nullptr; }
};

#endif