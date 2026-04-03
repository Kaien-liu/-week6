#pragma once
#include "raylib.h"
#include <vector>
#include <fstream>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

enum BrickType {
    NORMAL,
    DOUBLE_SCORE,
    EXTRA_BALL,
    WIDER_PADDLE,
    GOLD_BRICK
};

struct Brick {
    Rectangle rect;
    bool active;
    BrickType type;
};

class Game {
public:
    void Init();
    void Update();
    void Draw();

    // ===== 测试用 getter =====
    const std::vector<Brick>& GetBricks() const { return bricks; }
    Color GetColorForTest(BrickType type) const { return GetBrickColor(type); }

private:
    enum GameState {
        MENU,
        PLAYING,
        PAUSED,
        GAMEOVER
    };

    GameState state;

    int screenWidth = 800;
    int screenHeight = 600;

    float paddleWidth = 100;
    float paddleHeight = 20;
    float ballSpeed = 5;

    int lives;
    int score;
    float timeElapsed;

    Rectangle paddle;

    std::vector<Vector2> balls;
    std::vector<Vector2> ballDirs;
    std::vector<Brick> bricks;

    int currentLevel = 1;

    void LoadConfig();
    void LoadLevel(int level);

    void UpdateMenu();
    void UpdatePlaying();
    void UpdatePaused();
    void UpdateGameOver();

    void DrawMenu();
    void DrawPlaying();
    void DrawPaused();
    void DrawGameOver();

    Color GetBrickColor(BrickType type) const; // ✅ 修改这里，加 const
};