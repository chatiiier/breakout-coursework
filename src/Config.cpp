#include "Config.h"
#include <string>

bool LoadConfig(const std::string& filename, Config& config) {
    config.screenWidth = 800;
    config.screenHeight = 600;
    config.targetFPS = 60;

    config.ballStartX = 400.0f;
    config.ballStartY = 530.0f;
    config.ballRadius = 10.0f;

    config.paddleX = 340.0f;
    config.paddleY = 550.0f;
    config.paddleWidth = 120.0f;
    config.paddleHeight = 15.0f;

    config.brickRows = 5;
    config.brickCols = 8;
    config.brickStartX = 50;
    config.brickStartY = 80;
    config.brickWidth = 85;
    config.brickHeight = 25;
    config.brickSpacingX = 95;
    config.brickSpacingY = 35;

    config.initialLives = 3;
    config.baseScorePerBrick = 10;

    config.perfTargetFPS = 60.0f;
    config.perfWarningThreshold = 0.8f;

    return true;
}