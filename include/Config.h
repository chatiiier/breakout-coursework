#ifndef BREAKOUT_CONFIG_H
#define BREAKOUT_CONFIG_H

#include <string>

struct Config {
    int screenWidth;
    int screenHeight;
    int targetFPS;

    float ballStartX;
    float ballStartY;
    float ballRadius;

    float paddleX;
    float paddleY;
    float paddleWidth;
    float paddleHeight;

    int brickRows;
    int brickCols;
    int brickStartX;
    int brickStartY;
    int brickWidth;
    int brickHeight;
    int brickSpacingX;
    int brickSpacingY;

    int initialLives;
    int baseScorePerBrick;
};

bool LoadConfig(const std::string& filename, Config& config);

#endif
