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
    : Game(NetworkRole::Offline, "", 12345) {
}

Game::Game(NetworkRole networkRoleValue, const std::string& remoteHostValue, uint16_t networkPortValue)
    : screenWidth(800),
      screenHeight(600),
      fontLoaded(false),
      leaderboard("scores.txt"),
      ball({400.0f, 300.0f}, {0.0f, 0.0f}, 10.0f),
      paddle(340.0f, 550.0f, 120.0f, 15.0f),
      secondPaddle(340.0f, 50.0f, 120.0f, 15.0f),
      glowSpawnAccumulator(0.0f),
      topScore(0),
      bottomScore(0),
      lives(3),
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
      slowBallFactor(0.65f),
      networkRole(networkRoleValue),
      remoteHost(remoteHostValue),
      networkPort(networkPortValue),
      networkMvpMode(networkRoleValue != NetworkRole::Offline),
      localInputSequence(0),
      snapshotSequence(0) {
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
    // Pong 模式下禁用 PowerUp
}

void Game::UpdatePowerUpEffects(float deltaTime) {
    // Pong 模式下禁用 PowerUp
}

void Game::UpdatePowerUps(float deltaTime) {
    // Pong 模式下禁用 PowerUp
}

void Game::DrawPowerUps() const {
    // Pong 模式下禁用 PowerUp
}

void Game::UpdateBallWithWorld(Ball& currentBall) {
    // Pong 模式下由 Update 中直接处理
}

void Game::InitNetworking() {
    if (networkRole == NetworkRole::Host) {
        networkManager.StartHost(networkPort);
    } else if (networkRole == NetworkRole::Client) {
        networkManager.StartClient(remoteHost, networkPort);
    }
}

void Game::ResetGame() {
    topScore = 0;
    bottomScore = 0;
    lives = 3;
    state = GameState::Ready;
    showLeaderboard = false;
    gameTime = 0.0f;

    // Pong 模式：初始化上下两个挡板（screenHeight = 600）
    paddle.SetX(340.0f);      // 下方挡板
    paddle.SetY(550.0f);
    secondPaddle.SetX(340.0f); // 上方挡板
    secondPaddle.SetY(50.0f);

    // 初始化球在中心
    ball.ResetToPaddle(400.0f, 300.0f);
    
    // 清理各种列表（禁用 bricks、powerUps、extraBalls）
    bricks.clear();
    powerUps.clear();
    particleSystem.Clear();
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
    secondPaddle.SetScreenWidth(screenWidth);
    normalPaddleWidth = paddle.GetWidth();
    expandedPaddleWidth = normalPaddleWidth * 1.5f;

    ResetGame();
    InitNetworking();
}

void Game::PollNetwork() {
    std::vector<NetworkEvent> events;
    networkManager.Service(events);

    for (const auto& event : events) {
        if (networkRole == NetworkRole::Host && event.type == NetworkEvent::Type::InputReceived) {
            remoteInput = event.input;
        } else if (networkRole == NetworkRole::Client && event.type == NetworkEvent::Type::SnapshotReceived) {
            ApplySnapshot(event.snapshot);
        } else if (event.type == NetworkEvent::Type::Disconnected) {
            remoteInput = InputState{};
        }
    }
}

InputState Game::BuildLocalInput() {
    InputState input;
    input.sequence = ++localInputSequence;
    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
        input.moveAxis -= 1.0f;
    }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
        input.moveAxis += 1.0f;
    }
    input.launchPressed = IsKeyPressed(KEY_SPACE) ? 1 : 0;
    input.pausePressed = IsKeyPressed(KEY_P) ? 1 : 0;
    input.restartPressed = IsKeyPressed(KEY_R) ? 1 : 0;
    return input;
}

void Game::ApplyInputToPaddle(const InputState& input, Paddle& targetPaddle, float speed) {
    if (input.moveAxis < -0.1f) {
        targetPaddle.MoveLeft(speed);
    } else if (input.moveAxis > 0.1f) {
        targetPaddle.MoveRight(speed);
    }
}

void Game::SendSnapshot() {
    if (networkRole != NetworkRole::Host || !networkManager.IsConnected()) {
        return;
    }

    GameSnapshot snapshot;
    snapshot.snapshotId = ++snapshotSequence;
    snapshot.gameState = static_cast<uint8_t>(state);
    snapshot.topScore = topScore;
    snapshot.bottomScore = bottomScore;
    snapshot.paddleTopX = secondPaddle.GetRect().x;    // 上方挡板
    snapshot.paddleBottomX = paddle.GetRect().x;       // 下方挡板
    snapshot.ballX = ball.GetPosition().x;
    snapshot.ballY = ball.GetPosition().y;
    snapshot.ballSpeedX = ball.GetSpeed().x;
    snapshot.ballSpeedY = ball.GetSpeed().y;
    snapshot.ballLaunched = ball.IsLaunched() ? 1 : 0;

    networkManager.SendSnapshot(snapshot);
}

void Game::ApplySnapshot(const GameSnapshot& snapshot) {
    state = static_cast<GameState>(snapshot.gameState);
    topScore = snapshot.topScore;
    bottomScore = snapshot.bottomScore;

    paddle.SetX(snapshot.paddleBottomX);      // 下方挡板
    secondPaddle.SetX(snapshot.paddleTopX);   // 上方挡板

    ball.Reset({snapshot.ballX, snapshot.ballY}, {snapshot.ballSpeedX, snapshot.ballSpeedY});
    ball.SetLaunched(snapshot.ballLaunched != 0);
}

void Game::Update() {
    PollNetwork();

    if (IsKeyPressed(KEY_L)) {
        showLeaderboard = !showLeaderboard;
    }

    InputState localInput = BuildLocalInput();

    if (networkRole == NetworkRole::Client) {
        networkManager.SendInputState(localInput);
        PollNetwork();
        return;
    }

    // Host 处理重新开始
    if (localInput.restartPressed || (networkRole == NetworkRole::Host && remoteInput.restartPressed)) {
        ResetGame();
    }

    switch (state) {
        case GameState::Ready: {
            // 上下两个挡板都可以移动
            ApplyInputToPaddle(localInput, paddle, 18.0f);  // 下方挡板
            if (networkRole == NetworkRole::Host) {
                ApplyInputToPaddle(remoteInput, secondPaddle, 18.0f);  // 上方挡板
            }

            // 球停留在下方挡板上
            ball.ResetToPaddle(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().y);

            particleSystem.Update(GetFrameTime());

            // 按空格从下方挡板发射球
            if (localInput.launchPressed || (networkRole == NetworkRole::Host && remoteInput.launchPressed)) {
                ball.Launch(paddle.GetRect().x + paddle.GetRect().width / 2, paddle.GetRect().width, paddle.GetRect().y, false);
                state = GameState::Playing;
            }
            break;
        }

        case GameState::Playing: {
            if (localInput.pausePressed || (networkRole == NetworkRole::Host && remoteInput.pausePressed)) {
                state = GameState::Paused;
                break;
            }

            float deltaTime = GetFrameTime();
            gameTime += deltaTime;

            particleSystem.Update(deltaTime);

            // 上下两个挡板都可以移动
            ApplyInputToPaddle(localInput, paddle, 18.0f);  // 下方挡板
            if (networkRole == NetworkRole::Host) {
                ApplyInputToPaddle(remoteInput, secondPaddle, 18.0f);  // 上方挡板
            }

            // Host 更新球的物理
            if (networkRole == NetworkRole::Host) {
                if (ball.IsLaunched()) {
                    ball.Move();
                    // BounceEdge 中 bounceTop=false 表示上边界漏球不反弹
                    ball.BounceEdge(screenWidth, screenHeight, false);
                    
                    // 检查与下方挡板的碰撞
                    ball.BouncePaddle(paddle.GetRect());
                    
                    // 检查与上方挡板的碰撞
                    ball.BouncePaddle(secondPaddle.GetRect());

                    // 检查上方漏球（球进入上方禁区）
                    if (ball.GetPosition().y < 0) {
                        bottomScore++;  // 下方得分
                        ball.SetLaunched(false);
                        state = GameState::Ready;
                    }
                    // 检查下方漏球（球进入下方禁区）
                    else if (ball.GetPosition().y > screenHeight) {
                        topScore++;  // 上方得分
                        ball.SetLaunched(false);
                        state = GameState::Ready;
                    }
                }
            }

            // 检查游戏是否结束（某一方得分达到 11 或相差达到 2）
            if (topScore >= 11 || bottomScore >= 11 ||
                std::abs(topScore - bottomScore) >= 2) {
                state = GameState::Victory;
            }
            break;
        }

        case GameState::Paused:
            if (localInput.pausePressed || (networkRole == NetworkRole::Host && remoteInput.pausePressed)) {
                state = GameState::Playing;
            }
            break;

        case GameState::Victory:
            break;

        case GameState::GameOver:
            break;
    }

    if (networkRole == NetworkRole::Host) {
        SendSnapshot();
    }
}

void Game::Draw() {
    BeginDrawing();
    ClearBackground(Color{30, 30, 40, 255});

    // 绘制边界
    DrawRectangle(0, 0, 5, screenHeight, GRAY);
    DrawRectangle(screenWidth - 5, 0, 5, screenHeight, GRAY);
    DrawRectangle(0, 0, screenWidth, 5, GRAY);
    DrawRectangle(0, screenHeight - 5, screenWidth, 5, GRAY);

    // 绘制中线
    for (int y = 0; y < screenHeight; y += 10) {
        DrawRectangle(screenWidth / 2 - 2, y, 4, 8, Fade(WHITE, 0.3f));
    }

    // 绘制挡板和球
    paddle.Draw();
    secondPaddle.Draw();

    if (state == GameState::Ready || ball.IsLaunched()) {
        ball.Draw();
    }

    // Pong 模式：显示上下得分
    DrawChineseText("上方:", 20, 8, 24, WHITE);
    DrawText(TextFormat("%d", topScore), 100, 10, 24, YELLOW);

    DrawChineseText("下方:", 700, 8, 24, WHITE);
    DrawText(TextFormat("%d", bottomScore), 770, 10, 24, YELLOW);

    if (state == GameState::Ready) {
        DrawChineseTextCentered("按空格发射", 300, 20, YELLOW);
    }

    DrawChineseText("P-暂停 R-重开", 300, 12, 18, Fade(WHITE, 0.6f));

    if (networkMvpMode) {
        std::string roleText = "NET " + NetProtocol::RoleToString(networkRole) + " | " + networkManager.GetStatusText();
        DrawText(roleText.c_str(), 20, screenHeight - 24, 18, Fade(WHITE, 0.75f));
    }

    if (state == GameState::Paused) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
        DrawChineseTextCentered("暂停", screenHeight / 2 - 40, 48, YELLOW);
        DrawChineseTextCentered("按 P 继续", screenHeight / 2 + 30, 24, WHITE);
    }

    if (state == GameState::Victory) {
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.85f));
        
        if (topScore > bottomScore) {
            DrawChineseTextCentered("上方胜利!", screenHeight / 2 - 80, 48, GREEN);
        } else {
            DrawChineseTextCentered("下方胜利!", screenHeight / 2 - 80, 48, GREEN);
        }
        
        DrawText(TextFormat("上方: %d  下方: %d", topScore, bottomScore), screenWidth / 2 - 120, screenHeight / 2 - 30, 28, YELLOW);
        DrawChineseTextCentered("按 R 重新开始", screenHeight / 2 + 90, 24, WHITE);
    }

    EndDrawing();
}

void Game::Run() {
    while (!WindowShouldClose()) {
        Update();
        Draw();
    }
}
