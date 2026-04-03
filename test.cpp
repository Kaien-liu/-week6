#include "Game.h"
#include <iostream>

// Color 比较函数
bool CompareColor(Color a, Color b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

int main() {
    std::cout << "Running Unit Tests...\n";

    Game g;
    g.Init();

    // -------------------------
    // 测试 1：砖块数量
    // -------------------------
    size_t expectedBricks = 6*12;
    bool brickTest = (g.GetBricks().size() == expectedBricks);
    std::cout << "TestBrickGeneration: " << (brickTest ? "PASS" : "FAIL") 
              << " (expected " << expectedBricks << ", got " << g.GetBricks().size() << ")\n";

    // -------------------------
    // 测试 2：砖块颜色
    // -------------------------
    bool colorTest = CompareColor(g.GetColorForTest(NORMAL), RED) &&
                     CompareColor(g.GetColorForTest(DOUBLE_SCORE), YELLOW) &&
                     CompareColor(g.GetColorForTest(EXTRA_BALL), GREEN) &&
                     CompareColor(g.GetColorForTest(WIDER_PADDLE), BLUE) &&
                     CompareColor(g.GetColorForTest(GOLD_BRICK), GOLD);

    std::cout << "TestGetBrickColor: " << (colorTest ? "PASS" : "FAIL") << "\n";

    std::cout << "Unit Tests Finished!\n";
    return 0;
}