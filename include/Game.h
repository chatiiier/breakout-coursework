#pragma once

#include "raylib.h"
#include "Ball.h"
#include "Paddle.h"
#include "Brick.h"
#include "Config.h"
#include "PowerUp.h"
#include "ParticleSystem.h"
#include "NetProtocol.h"
#include "NetworkManager.h"

#include <string>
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
    Game(NetworkRole networkRole = NetworkRole::Offline,
         const std::string& remoteHost = "",
         uint16_t networkPort = 12345);
    ~Game();

    void Run();

private:
    void Init();
    void InitNetworking();
    void Update();
    void Draw();
    void ResetGame();
    void PollNetwork();
    InputState BuildLocalInput();
    void ApplyInputToPaddle(const InputState& input, Paddle& targetPaddle, float speed);
    void SendSnapshot();
    void ApplySnapshot(const GameSnapshot& snapshot);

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
    Paddle paddle;       // 下方挡板
    Paddle secondPaddle; // 上方挡板
    std::vector<Brick> bricks;
    std::vector<PowerUp> powerUps;

    ParticleSystem particleSystem;
    float glowSpawnAccumulator;

    Color brickColors[5];

    int topScore;       // Pong: 上方得分
    int bottomScore;    // Pong: 下方得分
    int lives;          // 保留用于兼容性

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

    NetworkRole networkRole;
    std::string remoteHost;
    uint16_t networkPort;
    bool networkMvpMode;
    NetworkManager networkManager;
    InputState remoteInput;
    uint32_t localInputSequence;
    uint32_t snapshotSequence;
};
