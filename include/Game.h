#pragma once

#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include "Config.h"
#include "PowerUp.h"
#include "ParticleSystem.h"

#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

struct ScoreEntry {
    char name[32];
    int score;
    time_t timestamp;
};

class Leaderboard {
private:
    static const int MAX_ENTRIES = 10;
    ScoreEntry entries[MAX_ENTRIES];
    int count;
    const char* filename;

public:
    Leaderboard(const char* file);

    void Load();
    void Save();
    int AddScore(const char* name, int score);
    bool GetEntry(int rank, ScoreEntry& entry);
    int GetCount();
    bool CanEnter(int score);
};

enum class GameState {
    Ready,
    Playing,
    Paused,
    Victory,
    GameOver
};

class Game {
public:
    Game();
    ~Game();

    void Run();

private:
    void Init();
    void Update();
    void Draw();
    void ResetGame();

    void InitChineseFont();
    void DrawChineseText(const char* text, int x, int y, int fontSize, Color color);
    void DrawChineseTextCentered(const char* text, int y, int fontSize, Color color);
    int CalculateScore(int baseScore, float gameTime);

    void SpawnPowerUpAt(Vector2 position);
    void UpdatePowerUps(float deltaTime);
    void DrawPowerUps() const;
    void ActivatePowerUp(PowerUpType type);
    void UpdatePowerUpEffects(float deltaTime);
    void UpdateBallWithWorld(Ball& currentBall);

private:
    Config config;

    int screenWidth;
    int screenHeight;

    Font chineseFont;
    bool fontLoaded;

    Leaderboard leaderboard;

    Ball ball;
    std::vector<Ball> extraBalls;
    Paddle paddle;
    std::vector<Brick> bricks;
    std::vector<PowerUp> powerUps;

    ParticleSystem particleSystem;
    float glowSpawnAccumulator;

    Color brickColors[5];

    int score;
    int lives;
    int winCount;
    int playerRank;

    GameState state;
    bool showLeaderboard;

    float gameTime;

    bool expandPaddleActive;
    float expandPaddleTimer;
    float expandPaddleDuration;
    float normalPaddleWidth;
    float expandedPaddleWidth;

    bool slowBallActive;
    float slowBallTimer;
    float slowBallDuration;
    float slowBallFactor;
};