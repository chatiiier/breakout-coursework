#include "Game.h"
#include <algorithm>
#include <cmath>

namespace {
    constexpr float kPi = 3.1415926f;

    float VecLength(Vector2 v) {
        return std::sqrt(v.x * v.x + v.y * v.y);
    }

    Vector2 ScaleVector(Vector2 v, float factor) {
        return { v.x * factor, v.y * factor };
    }

    Vector2 RotateVector(Vector2 v, float degrees) {
        float rad = degrees * kPi / 180.0f;
        float c = std::cos(rad);
        float s = std::sin(rad);
        return {
            v.x * c - v.y * s,
            v.x * s + v.y * c
        };
    }

    Color GetPowerUpColor(PowerUpType type) {
        switch (type) {
            case PowerUpType::ExpandPaddle:
                return GREEN;
            case PowerUpType::SlowBall:
                return SKYBLUE;
            case PowerUpType::MultiBall:
                return ORANGE;
        }
        return WHITE;
    }
}

Leaderboard::Leaderboard(const char* file) : count(0), filename(file) {
    Load();
}

void Leaderboard::Load() {
    FILE* f = fopen(filename, "r");
    if (f) {
        count = 0;
        while (count < MAX_ENTRIES &&
               fscanf(f, "%31s %d %ld", entries[count].name, &entries[count].score, &entries[count].timestamp) == 3) {
            count++;
        }
        fclose(f);
    }
}

void Leaderboard::Save() {
    FILE* f = fopen(filename, "w");
    if (f) {
        for (int i = 0; i < count; i++) {
            fprintf(f, "%s %d %ld\n", entries[i].name, entries[i].score, entries[i].timestamp);
        }
        fclose(f);
    }
}

int Leaderboard::AddScore(const char* name, int score) {
    if (count >= MAX_ENTRIES && score <= entries[count - 1].score) return 0;

    ScoreEntry newEntry;
    strncpy(newEntry.name, name, 31);
    newEntry.name[31] = '\0';
    newEntry.score = score;
    newEntry.timestamp = time(nullptr);

    int pos = 0;
    while (pos < count && entries[pos].score >= score) pos++;

    if (count < MAX_ENTRIES) count++;

    for (int i = count - 1; i > pos; i--) {
        entries[i] = entries[i - 1];
    }

    entries[pos] = newEntry;
    Save();
    return pos + 1;
}

bool Leaderboard::GetEntry(int rank, ScoreEntry& entry) {
    if (rank > 0 && rank <= count) {
        entry = entries[rank - 1];
        return true;
    }
    return false;
}

int Leaderboard::GetCount() {
    return count;
}

bool Leaderboard::CanEnter(int score) {
    return count < MAX_ENTRIES || score > entries[count - 1].score;
}

Game::Game()
    : screenWidth(800),
      screenHeight(600),
      fontLoaded(false),
      leaderboard("scores.txt"),
      ball({400.0f, 530.0f}, {0.0f, 0.0f}, 10.0f),
      paddle(340.0f, 550.0f, 120.0f, 15.0f),
      glowSpawnAccumulator(0.0f),
      score(0),
      lives(3),
      winCount(0),
      playerRank(0),
      state(GameState::Ready),
      showLeaderboard(false),
      gameTime(0.0f),
      expandPaddleActive(false),
      expandPaddleTimer(0.0f),
      expandPaddleDuration(8.0f),
      normalPaddleWidth(120.0f),
      expandedPaddleWidth(180.0f),
      slowBallActive(false),
      slowBallTimer(0.0f),
      slowBallDuration(8.0f),
      slowBallFactor(0.65f) {
    // 美观的渐变色方案 - 从暖色到冷色的和谐过渡
    // 第1行 (顶部) - 珊瑚红/玫瑰色
    brickColors[0] = Color{255, 107, 107, 255};   // 珊瑚红
    // 第2行 - 暖橙色
    brickColors[1] = Color{255, 159, 67, 255};    // 柔和橙
    // 第3行 - 金黄色
    brickColors[2] = Color{255, 203, 71, 255};    // 暖金黄
    // 第4行 - 薄荷绿
    brickColors[3] = Color{72, 219, 151, 255};    // 清新薄荷绿
    // 第5行 - 天蓝色
    brickColors[4] = Color{77, 171, 247, 255};    // 柔和天蓝

    Init();
}

Game::~Game() {
    CloseWindow();
}

void Game::InitChineseFont() {
    const char* text = "分数生命暂停继续重新开始游戏结束胜利排行榜第名按P暂停按R重新开始时间倍率落地惩罚恭喜进入空格发射等待道具加长挡板减速球多球剩余粒子光晕";
    int codepointCount = 0;
    int* codepoints = LoadCodepoints(text, &codepointCount);

    const char* fontPaths[] = {
        "../fonts/NotoSansSC.otf",
        "/home/cly/Test/Breakout/fonts/NotoSansSC.otf",
        "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",
        "/mnt/c/Windows/Fonts/msyh.ttc"
    };

    printf("正在尝试加载中文字体...\n");
    for (int i = 0; i < 4; i++) {
        if (FileExists(fontPaths[i])) {
            printf("  找到字体文件: %s\n", fontPaths[i]);
            chineseFont = LoadFontEx(fontPaths[i], 48, codepoints, codepointCount);
            if (chineseFont.texture.id != 0) {
                printf("  字体加载成功！\n");
                fontLoaded = true;
                break;
            }
        }
    }

    if (!fontLoaded) {
        printf("警告: 字体加载失败，使用默认字体\n");
        chineseFont = GetFontDefault();
    }

    UnloadCodepoints(codepoints);
}

void Game::DrawChineseText(const char* text, int x, int y, int fontSize, Color color) {
    Vector2 pos = {(float)x, (float)y};
    DrawTextEx(chineseFont, text, pos, (float)fontSize, 2, color);
}

void Game::DrawChineseTextCentered(const char* text, int y, int fontSize, Color color) {
    Vector2 size = MeasureTextEx(chineseFont, text, (float)fontSize, 2);
    DrawChineseText(text, (GetScreenWidth() - (int)size.x) / 2, y, fontSize, color);
}

int Game::CalculateScore(int baseScore, float gameTime) {
    float multiplier = 5.0f - gameTime * 0.05f;
    if (multiplier < 1.0f) multiplier = 1.0f;
    return (int)(baseScore * multiplier);
}

void Game::SpawnPowerUpAt(Vector2 position) {
    PowerUpType type = static_cast<PowerUpType>(rand() % 3);
    powerUps.emplace_back(type, position);
}

void Game::ActivatePowerUp(PowerUpType type) {
    switch (type) {
        case PowerUpType::ExpandPaddle:
            paddle.SetWidth(expandedPaddleWidth);
            expandPaddleActive = true;
            expandPaddleTimer = expandPaddleDuration;
            score += 50;
            break;

        case PowerUpType::SlowBall:
            if (!slowBallActive) {
                if (ball.IsLaunched()) {
                    ball.SetSpeed(ScaleVector(ball.GetSpeed(), slowBallFactor));
                }
                for (auto& extraBall : extraBalls) {
                    if (extraBall.IsLaunched()) {
                        extraBall.SetSpeed(ScaleVector(extraBall.GetSpeed(), slowBallFactor));
                    }
                }
            }
            slowBallActive = true;
            slowBallTimer = slowBallDuration;
            score += 30;
            break;

        case PowerUpType::MultiBall: {
            score += 40;

            int totalBalls = (ball.IsLaunched() ? 1 : 0) + (int)extraBalls.size();
            if (totalBalls >= 3) {
                break;
            }

            Ball* sourceBall = nullptr;
            if (ball.IsLaunched()) {
                sourceBall = &ball;
            } else if (!extraBalls.empty()) {
                sourceBall = &extraBalls.front();
            }

            if (!sourceBall) {
                break;
            }

            Vector2 sourcePos = sourceBall->GetPosition();
            Vector2 baseSpeed = sourceBall->GetSpeed();

            if (VecLength(baseSpeed) < 0.01f) {
                break;
            }

            int ballsToAdd = std::min(2, 3 - totalBalls);
            float spreadAngles[2] = {-18.0f, 18.0f};

            for (int i = 0; i < ballsToAdd; i++) {
                Vector2 newSpeed = RotateVector(baseSpeed, spreadAngles[i]);
                Ball newBall(sourcePos, newSpeed, sourceBall->GetRadius());
                newBall.Reset(sourcePos, newSpeed);
                newBall.SetLaunched(true);
                extraBalls.push_back(newBall);
            }
            break;
        }
    }
}

void Game::UpdatePowerUpEffects(float deltaTime) {
    if (expandPaddleActive) {
        expandPaddleTimer -= deltaTime;
        if (expandPaddleTimer <= 0.0f) {
            expandPaddleActive = false;
            expandPaddleTimer = 0.0f;
            paddle.SetWidth(normalPaddleWidth);
        }
    }

    if (slowBallActive) {
        slowBallTimer -= deltaTime;
        if (slowBallTimer <= 0.0f) {
            slowBallActive = false;
            slowBallTimer = 0.0f;

            if (ball.IsLaunched()) {
                ball.SetSpeed(ScaleVector(ball.GetSpeed(), 1.0f / slowBallFactor));
            }
            for (auto& extraBall : extraBalls) {
                if (extraBall.IsLaunched()) {
                    extraBall.SetSpeed(ScaleVector(extraBall.GetSpeed(), 1.0f / slowBallFactor));
                }
            }
        }
    }
}

void Game::UpdatePowerUps(float deltaTime) {
    glowSpawnAccumulator += deltaTime;
    bool emitGlow = false;

    if (glowSpawnAccumulator >= 0.05f) {
        glowSpawnAccumulator = 0.0f;
        emitGlow = true;
    }

    for (auto& powerUp : powerUps) {
        powerUp.Update(deltaTime);

        if (powerUp.IsActive() && emitGlow) {
            particleSystem.EmitPowerUpGlow(powerUp.GetRect(), GetPowerUpColor(powerUp.GetType()));
        }

        if (powerUp.IsActive() && CheckCollisionRecs(powerUp.GetRect(), paddle.GetRect())) {
            ActivatePowerUp(powerUp.GetType());
            powerUp.Collect();
        }
    }

    powerUps.erase(
        std::remove_if(powerUps.begin(), powerUps.end(),
            [this](const PowerUp& powerUp) {
                return powerUp.IsOffScreen(screenHeight) || !powerUp.IsActive();
            }),
        powerUps.end()
    );
}

void Game::DrawPowerUps() const {
    for (const auto& powerUp : powerUps) {
        powerUp.Draw();
    }
}

void Game::UpdateBallWithWorld(Ball& currentBall) {
    if (!currentBall.IsLaunched()) return;

    currentBall.ApplyGravity();
    currentBall.Move();
    currentBall.BounceEdge(screenWidth, screenHeight);
    currentBall.BouncePaddle(paddle.GetRect());

    for (auto& brick : bricks) {
        if (brick.IsActive() && currentBall.CheckBrickCollision(brick.GetRect())) {
            Rectangle brickRect = brick.GetRect();

            particleSystem.EmitBrickBreak(brickRect, GOLD);

            brick.SetActive(false);
            score += CalculateScore(config.baseScorePerBrick, gameTime);
            winCount--;

            if (rand() % 100 < 30) {
                Vector2 spawnPos = {
                    brickRect.x + brickRect.width / 2.0f - 12.0f,
                    brickRect.y + brickRect.height / 2.0f - 12.0f
                };
                SpawnPowerUpAt(spawnPos);
            }

            break;
        }
    }
}

void Game::ResetGame() {
    score = 0;
    lives = config.initialLives;
    state = GameState::Ready;
    showLeaderboard = false;
    gameTime = 0.0f;
    playerRank = 0;

    expandPaddleActive = false;
    expandPaddleTimer = 0.0f;
    paddle.SetWidth(normalPaddleWidth);

    slowBallActive = false;
    slowBallTimer = 0.0f;

    ball.ResetToPaddle(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().y);
    extraBalls.clear();
    powerUps.clear();
    particleSystem.Clear();
    glowSpawnAccumulator = 0.0f;
    bricks.clear();

    for (int row = 0; row < config.brickRows; row++) {
        for (int col = 0; col < config.brickCols; col++) {
            bricks.emplace_back(
                config.brickStartX + col * config.brickSpacingX,
                config.brickStartY + row * config.brickSpacingY,
                config.brickWidth,
                config.brickHeight,
                brickColors[row]
            );
        }
    }

    winCount = (int)bricks.size();
}

void Game::Init() {
    srand((unsigned)time(nullptr));
    LoadConfig("assets/config.json", config);

    screenWidth = config.screenWidth;
    screenHeight = config.screenHeight;
    lives = config.initialLives;

    InitWindow(screenWidth, screenHeight, "Breakout - Enhanced Edition");
    SetTargetFPS(config.targetFPS);
    InitChineseFont();

    paddle.SetScreenWidth(screenWidth);
    normalPaddleWidth = paddle.GetWidth();
    expandedPaddleWidth = normalPaddleWidth * 1.5f;

    ResetGame();
}

void Game::Update() {
    if (IsKeyPressed(KEY_R)) {
        ResetGame();
    }

    if (IsKeyPressed(KEY_L)) {
        showLeaderboard = !showLeaderboard;
    }

    switch (state) {
        case GameState::Ready:
            if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) paddle.MoveLeft(18.0f);
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) paddle.MoveRight(18.0f);

            ball.ResetToPaddle(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().y);

            UpdatePowerUps(GetFrameTime());
            UpdatePowerUpEffects(GetFrameTime());
            particleSystem.Update(GetFrameTime());

            if (IsKeyPressed(KEY_SPACE)) {
                ball.Launch(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().width);
                if (slowBallActive) {
                    ball.SetSpeed(ScaleVector(ball.GetSpeed(), slowBallFactor));
                }
                state = GameState::Playing;
            }
            break;

        case GameState::Playing: {
            if (IsKeyPressed(KEY_P)) {
                state = GameState::Paused;
                break;
            }

            float deltaTime = GetFrameTime();
            gameTime += deltaTime;

            UpdatePowerUps(deltaTime);
            UpdatePowerUpEffects(deltaTime);
            particleSystem.Update(deltaTime);

            float currentSpeed = (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) ? 28.0f : 18.0f;

            if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) paddle.MoveLeft(currentSpeed);
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) paddle.MoveRight(currentSpeed);

            UpdateBallWithWorld(ball);
            for (auto& extraBall : extraBalls) {
                UpdateBallWithWorld(extraBall);
            }

            if (ball.IsLaunched() && ball.GetPosition().y > screenHeight + 50) {
                ball.SetLaunched(false);
            }

            extraBalls.erase(
                std::remove_if(extraBalls.begin(), extraBalls.end(),
                    [this](Ball& extraBall) {
                        return !extraBall.IsLaunched() || extraBall.GetPosition().y > screenHeight + 50;
                    }),
                extraBalls.end()
            );

            if (winCount <= 0) {
                state = GameState::Victory;
                if (leaderboard.CanEnter(score)) {
                    playerRank = leaderboard.AddScore("Player", score);
                }
                break;
            }

            if (!ball.IsLaunched() && extraBalls.empty()) {
                lives--;
                score -= 50;
                if (score < 0) score = 0;

                if (lives <= 0) {
                    state = GameState::GameOver;
                    if (leaderboard.CanEnter(score)) {
                        playerRank = leaderboard.AddScore("Player", score);
                    }
                } else {
                    ball.ResetToPaddle(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().y);
                    extraBalls.clear();
                    state = GameState::Ready;
                }
            }
            break;
        }

        case GameState::Paused:
            if (IsKeyPressed(KEY_P)) {
                state = GameState::Playing;
            }
            break;

        case GameState::Victory:
            break;

        case GameState::GameOver:
            break;
    }
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(Color{30, 30, 40, 255});

    DrawRectangle(0, 0, 5, screenHeight, GRAY);
    DrawRectangle(screenWidth - 5, 0, 5, screenHeight, GRAY);
    DrawRectangle(0, 0, screenWidth, 5, GRAY);

    for (auto& brick : bricks) brick.Draw();
    paddle.Draw();

    if (state == GameState::Ready || ball.IsLaunched()) {
        ball.Draw();
    }

    for (auto& extraBall : extraBalls) {
        extraBall.Draw();
    }

    particleSystem.Draw();
    DrawPowerUps();

    DrawChineseText("分数:", 20, 8, 24, WHITE);
    DrawText(TextFormat("%d", score), 80, 10, 24, YELLOW);

    DrawChineseText("生命:", 650, 8, 24, WHITE);
    DrawText(TextFormat("%d", lives), 710, 10, 24, lives > 1 ? GREEN : RED);

    DrawChineseText("时间:", 20, 35, 20, Fade(WHITE, 0.8f));
    DrawText(TextFormat("%.1f秒", gameTime), 75, 37, 20, Fade(WHITE, 0.8f));

    float currentMultiplier = 5.0f - gameTime * 0.05f;
    if (currentMultiplier < 1.0f) currentMultiplier = 1.0f;
    DrawText(TextFormat("x%.1f", currentMultiplier), 140, 37, 20, currentMultiplier > 2.0f ? GREEN : Fade(WHITE, 0.5f));

    if (expandPaddleActive) {
        DrawChineseText("加长挡板:", 240, 35, 20, GREEN);
        DrawText(TextFormat("%.1f秒", expandPaddleTimer), 345, 37, 20, GREEN);
    }

    if (slowBallActive) {
        DrawChineseText("减速球:", 430, 35, 20, SKYBLUE);
        DrawText(TextFormat("%.1f秒", slowBallTimer), 515, 37, 20, SKYBLUE);
    }

    if (!extraBalls.empty()) {
        DrawChineseText("多球:", 600, 35, 20, ORANGE);
        DrawText(TextFormat("x%d", (int)extraBalls.size() + (ball.IsLaunched() ? 1 : 0)), 655, 37, 20, ORANGE);
    }

    if (state == GameState::Ready) {
        DrawChineseTextCentered("按空格发射", 55, 20, YELLOW);
    }

    DrawChineseText("P-暂停 R-重开 L-排行", 280, 12, 18, Fade(WHITE, 0.6f));

    if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) {
        DrawText(">>> BOOST <<<", 350, 575, 18, YELLOW);
    }

    if (state == GameState::Paused) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
        DrawChineseTextCentered("暂停", screenHeight / 2 - 40, 48, YELLOW);
        DrawChineseTextCentered("按 P 继续", screenHeight / 2 + 30, 24, WHITE);
    }

    if (state == GameState::Victory || state == GameState::GameOver) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.85f));
        if (state == GameState::Victory) {
            DrawChineseTextCentered("胜利!", screenHeight / 2 - 80, 48, GREEN);
            DrawText(TextFormat("FINAL SCORE: %d", score), screenWidth / 2 - 100, screenHeight / 2 - 30, 28, YELLOW);
        } else {
            DrawChineseTextCentered("游戏结束", screenHeight / 2 - 80, 48, RED);
            DrawText(TextFormat("SCORE: %d", score), screenWidth / 2 - 60, screenHeight / 2 - 30, 28, YELLOW);
        }

        if (playerRank > 0) {
            char rankText[64];
            sprintf(rankText, "恭喜进入排行榜第%d名!", playerRank);
            DrawChineseTextCentered(rankText, screenHeight / 2 + 40, 24, GOLD);
        }

        DrawChineseTextCentered("按 R 重新开始", screenHeight / 2 + 90, 24, WHITE);
    }

    if (showLeaderboard) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.9f));
        DrawChineseTextCentered("排行榜", 40, 36, GOLD);

        DrawText("RANK", 150, 90, 20, Fade(WHITE, 0.6f));
        DrawText("NAME", 250, 90, 20, Fade(WHITE, 0.6f));
        DrawText("SCORE", 450, 90, 20, Fade(WHITE, 0.6f));
        DrawText("DATE", 550, 90, 20, Fade(WHITE, 0.6f));
        DrawLine(150, 115, 700, 115, Fade(WHITE, 0.3f));

        for (int i = 0; i < leaderboard.GetCount() && i < 10; i++) {
            ScoreEntry entry;
            if (leaderboard.GetEntry(i + 1, entry)) {
                int y = 130 + i * 35;
                Color rowColor = (i == 0) ? GOLD : (i == 1) ? Color{192, 192, 192, 255} : (i == 2) ? Color{205, 127, 50, 255} : WHITE;

                DrawText(TextFormat("#%d", i + 1), 150, y, 22, rowColor);
                DrawText(entry.name, 250, y, 22, rowColor);
                DrawText(TextFormat("%d", entry.score), 450, y, 22, rowColor);

                char dateStr[32];
                strftime(dateStr, sizeof(dateStr), "%m/%d", localtime(&entry.timestamp));
                DrawText(dateStr, 550, y, 20, Fade(rowColor, 0.7f));
            }
        }

        if (leaderboard.GetCount() == 0) {
            DrawChineseTextCentered("暂无记录", screenHeight / 2, 24, Fade(WHITE, 0.5f));
        }

        DrawChineseTextCentered("按 L 关闭排行榜", screenHeight - 50, 20, Fade(WHITE, 0.5f));
    }

    EndDrawing();
}

void Game::Run() {
    while (!WindowShouldClose()) {
        Update();
        Draw();
    }
}