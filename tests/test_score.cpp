#include <cassert>
#include <iostream>

int CalculateScoreForTest(int baseScore, float gameTime) {
    float multiplier = 5.0f - gameTime * 0.05f;
    if (multiplier < 1.0f) multiplier = 1.0f;
    return static_cast<int>(baseScore * multiplier);
}

int main() {
    assert(CalculateScoreForTest(10, 0.0f) == 50);
    assert(CalculateScoreForTest(10, 20.0f) == 40);
    assert(CalculateScoreForTest(10, 80.0f) == 10);
    assert(CalculateScoreForTest(10, 200.0f) == 10);

    std::cout << "test_score passed!" << std::endl;
    return 0;
}