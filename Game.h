#pragma once
#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <string>
#include <fstream>
#include <memory>
#include <map>
#include "nlohmann/json.hpp"

using json = nlohmann::json;

class Game;

enum BrickType {
    BRICK_NORMAL,
    BRICK_POWERUP
};

enum class PowerUpType {
    PADDLE_EXTEND,
    SLOW_BALL,
    EXTRA_LIFE,
    MULTI_BALL,
    STICKY_PADDLE,
    DOUBLE_SCORE,
    GOLD_SCORE
};

struct Brick {
    Rectangle rect;
    bool active;
    BrickType type;
    PowerUpType powerUpType;
    Color color;
};

struct Particle {
    Vector2 pos;
    Vector2 vel;
    Color color;
    float life;
    float size;
    bool useGravity;
};

struct FallingPowerUp {
    Vector2 pos;
    Vector2 vel;
    PowerUpType type;
    float radius;
    float glowTimer;
    bool active;
};

class PowerUpEffect {
public:
    virtual ~PowerUpEffect() = default;
    virtual void Apply(Game* game) = 0;
    virtual void Update(Game* game, float dt) = 0;
    virtual void Remove(Game* game) = 0;
    virtual bool IsFinished() const = 0;
    virtual float GetRemainingTime() const = 0;
    virtual PowerUpType GetType() const = 0;
    virtual void Stack(const PowerUpEffect* other) = 0;
};

class Game {
public:
    void Init();
    void Update();
    void Draw();

    Rectangle& GetPaddle() { return paddle; }
    std::vector<Vector2>& GetBalls() { return balls; }
    std::vector<Vector2>& GetBallDirs() { return ballDirs; }
    int& GetLives() { return lives; }
    int& GetScore() { return score; }
    float GetBallSpeed() const { return ballSpeed; }
    void SetBallSpeed(float speed) { ballSpeed = speed; }
    std::vector<std::unique_ptr<PowerUpEffect>>& GetActivePowerUps() { return activePowerUps; }
    float GetTimeElapsed() const { return timeElapsed; }
    int GetScoreMultiplier() const { return scoreMultiplier; }
    void SetScoreMultiplier(int mult) { scoreMultiplier = mult; }

private:
    enum GameState {
        MENU,
        PLAYING,
        PAUSED,
        GAMEOVER,
        VICTORY
    };

    GameState state;
    int screenWidth = 800;
    int screenHeight = 600;

    struct LevelConfig {
        float paddleWidth;
        float ballSpeed;
        int lives;
    };
    std::vector<LevelConfig> levelConfigs;
    int currentLevel = 1;

    float paddleWidth;
    float paddleHeight = 20;
    float ballSpeed;
    int lives;
    int score;
    int scoreMultiplier = 1;
    float timeElapsed;

    Rectangle paddle;
    std::vector<Vector2> balls;
    std::vector<Vector2> ballDirs;

    std::vector<Brick> bricks;
    std::vector<FallingPowerUp> fallingPowerUps;
    std::vector<Particle> particles;
    std::vector<std::unique_ptr<PowerUpEffect>> activePowerUps;

    std::vector<std::vector<Vector2>> ballTrails;
    int maxTrailLength = 15;

    json powerUpConfig;
    std::map<PowerUpType, float> dropProbabilities;
    std::map<PowerUpType, float> durations;

    // 胜利动画相关
    float victoryTimer = 0.0f;
    bool victoryAnimationDone = false;

    void LoadConfig();
    void LoadLevelConfigs();
    void LoadLevel(int level);
    void SwitchToLevel(int level);
    void TriggerVictory();

    void UpdateMenu();
    void UpdatePlaying();
    void UpdatePaused();
    void UpdateGameOver();
    void UpdateVictory();

    void DrawMenu();
    void DrawPlaying();
    void DrawPaused();
    void DrawGameOver();
    void DrawVictory();

    void UpdateBalls(float dt);
    void UpdateParticles(float dt);
    void UpdateFallingPowerUps(float dt);
    void UpdateActivePowerUps(float dt);
    void SpawnPowerUp(Vector2 pos, PowerUpType type);
    void ApplyPowerUp(PowerUpType type);
    void CheckPowerUpCollisions();
    void CheckBrickCollisions(int ballIndex);
    void SpawnBrickExplosion(Brick& brick);
    void SpawnCollisionSpark(Vector2 pos, Vector2 normal);

    Color GetBrickColor(BrickType type, PowerUpType ptype = PowerUpType::PADDLE_EXTEND);
    Color GetPowerUpColor(PowerUpType type);
    void DrawPowerUpIcon(PowerUpType type, Vector2 center, float radius, Color color);

    friend class PaddleExtendEffect;
    friend class SlowBallEffect;
    friend class ExtraLifeEffect;
    friend class MultiBallEffect;
    friend class StickyPaddleEffect;
    friend class DoubleScoreEffect;
    friend class GoldScoreEffect;
};