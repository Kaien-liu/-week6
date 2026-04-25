// Game.cpp
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI

#include "Game.h"
#include <cmath>
#include <algorithm>
#include <cstring>

// ==================== 道具效果类 ====================
class PaddleExtendEffect : public PowerUpEffect {
    Game* game = nullptr;
    float duration;
    float timer;
    float extendAmount = 50.0f;
    float appliedWidth = 0.0f;
public:
    PaddleExtendEffect(float dur) : duration(dur), timer(dur) {}
    void Apply(Game* g) override {
        game = g;
        appliedWidth = extendAmount;
        int idx = g->GetNetRole() == ROLE_OFFLINE ? 0 : g->GetMyPlayerIndex();
        game->GetPaddle(idx).width += appliedWidth;
    }
    void Update(Game* g, float dt) override {
        timer -= dt;
        if (timer <= 0) Remove(g);
    }
    void Remove(Game* g) override {
        if (game && appliedWidth > 0) {
            int idx = game->GetNetRole() == ROLE_OFFLINE ? 0 : game->GetMyPlayerIndex();
            game->GetPaddle(idx).width -= appliedWidth;
            if (game->GetPaddle(idx).width < 20) game->GetPaddle(idx).width = 20;
            appliedWidth = 0;
        }
    }
    bool IsFinished() const override { return timer <= 0; }
    float GetRemainingTime() const override { return timer; }
    PowerUpType GetType() const override { return PowerUpType::PADDLE_EXTEND; }
    void Stack(const PowerUpEffect* other) override {
        auto* o = dynamic_cast<const PaddleExtendEffect*>(other);
        if (o && game) {
            timer = (std::max)(timer, o->timer);
            float extra = extendAmount;
            int idx = game->GetNetRole() == ROLE_OFFLINE ? 0 : game->GetMyPlayerIndex();
            game->GetPaddle(idx).width += extra;
            appliedWidth += extra;
        }
    }
};

class SlowBallEffect : public PowerUpEffect {
    Game* game = nullptr;
    float duration;
    float timer;
    float slowFactor = 0.5f;
    float originalSpeed = 5.0f;
public:
    SlowBallEffect(float dur) : duration(dur), timer(dur) {}
    void Apply(Game* g) override {
        game = g;
        originalSpeed = g->GetBallSpeed();
        g->SetBallSpeed(originalSpeed * slowFactor);
        for (auto& dir : g->GetBallDirs())
            dir = Vector2Scale(Vector2Normalize(dir), g->GetBallSpeed());
    }
    void Update(Game* g, float dt) override {
        timer -= dt;
        if (timer <= 0) Remove(g);
    }
    void Remove(Game* g) override {
        if (game) {
            game->SetBallSpeed(originalSpeed);
            for (auto& dir : game->GetBallDirs())
                dir = Vector2Scale(Vector2Normalize(dir), game->GetBallSpeed());
        }
    }
    bool IsFinished() const override { return timer <= 0; }
    float GetRemainingTime() const override { return timer; }
    PowerUpType GetType() const override { return PowerUpType::SLOW_BALL; }
    void Stack(const PowerUpEffect* other) override {
        auto* o = dynamic_cast<const SlowBallEffect*>(other);
        if (o) timer = (std::max)(timer, o->timer);
    }
};

class ExtraLifeEffect : public PowerUpEffect {
public:
    ExtraLifeEffect(float) {}
    void Apply(Game* g) override { g->GetLives()++; }
    void Update(Game*, float) override {}
    void Remove(Game*) override {}
    bool IsFinished() const override { return true; }
    float GetRemainingTime() const override { return 0; }
    PowerUpType GetType() const override { return PowerUpType::EXTRA_LIFE; }
    void Stack(const PowerUpEffect* other) override {}
};

class MultiBallEffect : public PowerUpEffect {
    Game* game = nullptr;
public:
    MultiBallEffect(float) {}
    void Apply(Game* g) override {
        game = g;
        size_t count = g->GetBalls().size();
        for (size_t i = 0; i < count; i++) {
            Vector2 newDir = { -g->GetBallDirs()[i].x, -g->GetBallDirs()[i].y };
            g->GetBalls().push_back(g->GetBalls()[i]);
            g->GetBallDirs().push_back(newDir);
        }
    }
    void Update(Game*, float) override {}
    void Remove(Game*) override {}
    bool IsFinished() const override { return true; }
    float GetRemainingTime() const override { return 0; }
    PowerUpType GetType() const override { return PowerUpType::MULTI_BALL; }
    void Stack(const PowerUpEffect* other) override { Apply(game); }
};

class StickyPaddleEffect : public PowerUpEffect {
    Game* game = nullptr;
    float duration;
    float timer;
    std::vector<bool> stuckFlags;
public:
    StickyPaddleEffect(float dur) : duration(dur), timer(dur) {}
    void Apply(Game* g) override {
        game = g;
        stuckFlags.resize(g->GetBalls().size(), false);
    }
    void Update(Game* g, float dt) override {
        timer -= dt;
        if (timer <= 0) Remove(g);
    }
    void Remove(Game* g) override {}
    bool IsFinished() const override { return timer <= 0; }
    float GetRemainingTime() const override { return timer; }
    PowerUpType GetType() const override { return PowerUpType::STICKY_PADDLE; }
    void Stack(const PowerUpEffect* other) override {
        auto* o = dynamic_cast<const StickyPaddleEffect*>(other);
        if (o) timer = (std::max)(timer, o->timer);
    }
    bool IsSticky() const { return timer > 0; }
    std::vector<bool>& GetStuckFlags() { return stuckFlags; }
};

class DoubleScoreEffect : public PowerUpEffect {
    Game* game = nullptr;
    float duration;
    float timer;
    int originalMultiplier = 1;
public:
    DoubleScoreEffect(float dur) : duration(dur), timer(dur) {}
    void Apply(Game* g) override {
        game = g;
        originalMultiplier = g->GetScoreMultiplier();
        g->SetScoreMultiplier(2);
    }
    void Update(Game* g, float dt) override {
        timer -= dt;
        if (timer <= 0) Remove(g);
    }
    void Remove(Game* g) override {
        if (game) game->SetScoreMultiplier(originalMultiplier);
    }
    bool IsFinished() const override { return timer <= 0; }
    float GetRemainingTime() const override { return timer; }
    PowerUpType GetType() const override { return PowerUpType::DOUBLE_SCORE; }
    void Stack(const PowerUpEffect* other) override {
        auto* o = dynamic_cast<const DoubleScoreEffect*>(other);
        if (o) timer = (std::max)(timer, o->timer);
    }
};

class GoldScoreEffect : public PowerUpEffect {
public:
    GoldScoreEffect(float) {}
    void Apply(Game* g) override { g->GetScore() += 100 * g->GetScoreMultiplier(); }
    void Update(Game*, float) override {}
    void Remove(Game*) override {}
    bool IsFinished() const override { return true; }
    float GetRemainingTime() const override { return 0; }
    PowerUpType GetType() const override { return PowerUpType::GOLD_SCORE; }
    void Stack(const PowerUpEffect* other) override { Apply(nullptr); }
};

// ==================== 辅助函数 ====================
const char* GetPowerUpName(PowerUpType type) {
    switch(type) {
        case PowerUpType::PADDLE_EXTEND: return "Wide Paddle";
        case PowerUpType::SLOW_BALL: return "Slow Ball";
        case PowerUpType::EXTRA_LIFE: return "Extra Life";
        case PowerUpType::MULTI_BALL: return "Multi Ball";
        case PowerUpType::STICKY_PADDLE: return "Sticky";
        case PowerUpType::DOUBLE_SCORE: return "Double Score";
        case PowerUpType::GOLD_SCORE: return "Gold Score";
        default: return "";
    }
}

// ==================== Game 实现：配置与初始化 ====================
void Game::LoadConfig() {
    std::ifstream pf("powerups.json");
    if (pf.is_open() && pf.peek() != std::ifstream::traits_type::eof()) {
        pf >> powerUpConfig;
    } else {
        powerUpConfig = {
            {"drop_probabilities", {
                {"PADDLE_EXTEND", 0.2f}, {"SLOW_BALL", 0.15f}, {"EXTRA_LIFE", 0.1f},
                {"MULTI_BALL", 0.15f}, {"STICKY_PADDLE", 0.1f}, {"DOUBLE_SCORE", 0.15f}, {"GOLD_SCORE", 0.15f}
            }},
            {"durations", {
                {"PADDLE_EXTEND", 10.0f}, {"SLOW_BALL", 8.0f},
                {"STICKY_PADDLE", 7.0f}, {"DOUBLE_SCORE", 12.0f}
            }}
        };
    }
    for (auto& el : powerUpConfig["drop_probabilities"].items()) {
        std::string key = el.key(); float val = el.value();
        if (key == "PADDLE_EXTEND") dropProbabilities[PowerUpType::PADDLE_EXTEND] = val;
        else if (key == "SLOW_BALL") dropProbabilities[PowerUpType::SLOW_BALL] = val;
        else if (key == "EXTRA_LIFE") dropProbabilities[PowerUpType::EXTRA_LIFE] = val;
        else if (key == "MULTI_BALL") dropProbabilities[PowerUpType::MULTI_BALL] = val;
        else if (key == "STICKY_PADDLE") dropProbabilities[PowerUpType::STICKY_PADDLE] = val;
        else if (key == "DOUBLE_SCORE") dropProbabilities[PowerUpType::DOUBLE_SCORE] = val;
        else if (key == "GOLD_SCORE") dropProbabilities[PowerUpType::GOLD_SCORE] = val;
    }
    for (auto& el : powerUpConfig["durations"].items()) {
        std::string key = el.key(); float val = el.value();
        if (key == "PADDLE_EXTEND") durations[PowerUpType::PADDLE_EXTEND] = val;
        else if (key == "SLOW_BALL") durations[PowerUpType::SLOW_BALL] = val;
        else if (key == "STICKY_PADDLE") durations[PowerUpType::STICKY_PADDLE] = val;
        else if (key == "DOUBLE_SCORE") durations[PowerUpType::DOUBLE_SCORE] = val;
    }
}

void Game::LoadLevelConfigs() {
    levelConfigs.resize(4);
    for (int i = 1; i <= 3; i++) {
        std::ifstream f("level" + std::to_string(i) + ".json");
        if (f.is_open()) {
            json j; f >> j;
            levelConfigs[i].paddleWidth = j.value("paddle_width", 100.0f);
            levelConfigs[i].ballSpeed = j.value("ball_speed", 5.0f);
            levelConfigs[i].lives = j.value("lives", 3);
        } else {
            levelConfigs[i] = { 100.0f + (i-1)*20.0f, 5.0f + (i-1)*1.5f, 3 - (i-1) };
        }
    }
}

void Game::LoadLevel(int level) {
    currentLevel = level;
    const auto& cfg = levelConfigs[level];
    float baseWidth = cfg.paddleWidth;
    ballSpeed = cfg.ballSpeed;
    lives = cfg.lives;

    paddles[0] = { screenWidth/4.0f - baseWidth/2, screenHeight - 50.0f, baseWidth, paddleHeight };
    paddles[1] = { 3.0f*screenWidth/4.0f - baseWidth/2, screenHeight - 50.0f, baseWidth, paddleHeight };

    balls.clear(); ballDirs.clear();
    balls.push_back({ screenWidth/2.0f, screenHeight/2.0f });
    ballDirs.push_back({ 0, -ballSpeed });

    bricks.clear();
    for (int row = 0; row < 6; row++) {
        for (int col = 0; col < 12; col++) {
            Brick b;
            b.rect = { float(col*65+40), float(row*30+40), 60, 20 };
            b.active = true;
            int r = rand() % 100;
            if (r < 60) {
                b.type = BRICK_NORMAL;
                b.color = ColorFromHSV((float)((row * 30) % 360), 0.8f, 0.9f);
            } else {
                b.type = BRICK_POWERUP;
                float totalProb = 0;
                for (auto& p : dropProbabilities) totalProb += p.second;
                float randProb = static_cast<float>(GetRandomValue(0, 1000)) / 1000.0f * totalProb;
                float accum = 0;
                for (auto& p : dropProbabilities) {
                    accum += p.second;
                    if (randProb <= accum) { b.powerUpType = p.first; break; }
                }
                b.color = GetPowerUpColor(b.powerUpType);
            }
            bricks.push_back(b);
        }
    }
    fallingPowerUps.clear(); particles.clear();
    ballTrails.clear(); ballTrails.resize(balls.size());
    scoreMultiplier = 1;
    victoryTimer = 0.0f;
}

void Game::SwitchToLevel(int level) {
    std::vector<std::unique_ptr<PowerUpEffect>> savedEffects;
    std::swap(savedEffects, activePowerUps);
    LoadLevel(level);
    for (auto& eff : savedEffects) {
        eff->Apply(this);
        activePowerUps.push_back(std::move(eff));
    }
    for (auto& eff : activePowerUps) {
        if (auto* sticky = dynamic_cast<StickyPaddleEffect*>(eff.get()))
            sticky->GetStuckFlags().resize(balls.size(), false);
    }
}

void Game::TriggerVictory() {
    state = STATE_VICTORY;
    victoryTimer = 0.0f;
    for (int i = 0; i < 50; i++) {
        Particle p;
        p.pos = { float(GetRandomValue(100,700)), float(GetRandomValue(100,500)) };
        p.vel = { GetRandomValue(-200,200)/50.0f, GetRandomValue(-300,0)/50.0f };
        p.color = ColorFromHSV((float)GetRandomValue(0,360), 1.0f, 1.0f);
        p.life = 1.5f; p.size = 5; p.useGravity = true;
        particles.push_back(p);
    }
}

void Game::Init() {
    LoadConfig();
    LoadLevelConfigs();
    state = STATE_MENU;
    netRole = ROLE_OFFLINE;
    score = 0;
    timeElapsed = 0;
    currentLevel = 1;
    LoadLevel(currentLevel);
    activePowerUps.clear();
    Disconnect(); // 确保网络断开
}

// ==================== 网络功能 ====================
void Game::StartHost(unsigned short port) {
    if (networkCore.StartHost(port)) {
        netRole = ROLE_HOST;
        myPlayerIndex = 0;
        connected = false;
        state = STATE_PLAYING;
    }
}

void Game::StartClient(const char* hostIP, unsigned short port) {
    if (networkCore.Connect(hostIP, port)) {
        netRole = ROLE_CLIENT;
        myPlayerIndex = 1;
        connected = false;
        state = STATE_PLAYING;
    }
}

void Game::Disconnect() {
    networkCore.Disconnect();
    connected = false;
    netRole = ROLE_OFFLINE;
}

bool Game::IsConnected() const {
    return networkCore.IsConnected();
}

void Game::ProcessNetworkEvents() {
    networkCore.Update([this](const uint8_t* data, size_t length) {
        this->OnNetworkData(data, length);
    });
    connected = networkCore.IsConnected();
}

void Game::OnNetworkData(const uint8_t* data, size_t length) {
    if (length < 1) return;
    switch (data[0]) {
        case 0x01: { // 对方挡板位置
            if (length >= 5) {
                float x;
                memcpy(&x, data + 1, sizeof(float));
                int other = (myPlayerIndex == 0) ? 1 : 0;
                paddles[other].x = Clamp(x, 0.0f, screenWidth - paddles[other].width);
            }
            break;
        }
        case 0x02: { // 球同步
            if (netRole == ROLE_CLIENT && length >= 2) {
                uint8_t count = data[1];
                balls.resize(count);
                ballDirs.resize(count);
                size_t offset = 2;
                for (int i = 0; i < count; i++) {
                    if (offset + 16 > length) break;
                    memcpy(&balls[i].x, data + offset, 4);
                    memcpy(&balls[i].y, data + offset + 4, 4);
                    memcpy(&ballDirs[i].x, data + offset + 8, 4);
                    memcpy(&ballDirs[i].y, data + offset + 12, 4);
                    offset += 16;
                }
            }
            break;
        }
        case 0x03: { // 砖块破坏
            if (length >= 3) {
                int idx = data[1] | (data[2] << 8);
                if (idx >= 0 && idx < (int)bricks.size() && bricks[idx].active) {
                    bricks[idx].active = false;
                    SpawnBrickExplosion(bricks[idx]);
                }
            }
            break;
        }
        case 0x04: { // 道具拾取
            if (length >= 2) {
                PowerUpType type = static_cast<PowerUpType>(data[1]);
                ApplyPowerUp(type);
            }
            break;
        }
    }
}

void Game::SendPaddlePosition() {
    if (!connected) return;
    uint8_t buffer[5];
    buffer[0] = 0x01;
    memcpy(buffer + 1, &paddles[myPlayerIndex].x, sizeof(float));
    networkCore.SendPacket(buffer, sizeof(buffer), false);
}

void Game::SendBallSync() {
    if (netRole != ROLE_HOST || !connected) return;
    size_t count = balls.size();
    size_t size = 1 + sizeof(uint8_t) + count * (sizeof(float) * 4);
    std::vector<uint8_t> buffer(size);
    buffer[0] = 0x02;
    buffer[1] = (uint8_t)count;
    size_t offset = 2;
    for (size_t i = 0; i < count; i++) {
        memcpy(buffer.data() + offset, &balls[i].x, sizeof(float));
        memcpy(buffer.data() + offset + 4, &balls[i].y, sizeof(float));
        memcpy(buffer.data() + offset + 8, &ballDirs[i].x, sizeof(float));
        memcpy(buffer.data() + offset + 12, &ballDirs[i].y, sizeof(float));
        offset += 16;
    }
    networkCore.SendPacket(buffer.data(), size, false);
}

void Game::SendBrickDestroyed(int brickIndex) {
    if (netRole != ROLE_HOST || !connected) return;
    uint8_t buffer[3] = { 0x03, (uint8_t)(brickIndex & 0xFF), (uint8_t)((brickIndex >> 8) & 0xFF) };
    networkCore.SendPacket(buffer, sizeof(buffer), true);
}

void Game::SendPowerUpCollected(PowerUpType type) {
    if (netRole != ROLE_HOST || !connected) return;
    uint8_t buffer[2] = { 0x04, (uint8_t)type };
    networkCore.SendPacket(buffer, sizeof(buffer), true);
}

// ==================== 游戏逻辑更新 ====================
void Game::Update() {
    switch(state) {
        case STATE_MENU: UpdateMenu(); break;
        case STATE_NET_MENU: UpdateNetMenu(); break;
        case STATE_PLAYING: UpdatePlaying(); break;
        case STATE_PAUSED: UpdatePaused(); break;
        case STATE_GAMEOVER: UpdateGameOver(); break;
        case STATE_VICTORY: UpdateVictory(); break;
    }
}

void Game::UpdateMenu() {
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_E)) {
        state = STATE_NET_MENU;
    }
    if (IsKeyPressed(KEY_ONE)) { SwitchToLevel(1); state = STATE_PLAYING; netRole = ROLE_OFFLINE; }
    if (IsKeyPressed(KEY_TWO)) { SwitchToLevel(2); state = STATE_PLAYING; netRole = ROLE_OFFLINE; }
    if (IsKeyPressed(KEY_THREE)) { SwitchToLevel(3); state = STATE_PLAYING; netRole = ROLE_OFFLINE; }
}

void Game::UpdateNetMenu() {
    if (IsKeyPressed(KEY_H)) {
        StartHost(12345);
    }
    if (IsKeyPressed(KEY_C)) {
        StartClient("127.0.0.1", 12345);
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        state = STATE_MENU;
    }
}

void Game::UpdatePaused() {
    if (IsKeyPressed(KEY_P)) state = STATE_PLAYING;
}

void Game::UpdateGameOver() {
    if (IsKeyPressed(KEY_R)) {
        currentLevel = 1;
        Init();
        state = STATE_MENU;
    }
}

void Game::UpdateVictory() {
    float dt = GetFrameTime();
    victoryTimer += dt;
    UpdateParticles(dt);
    if (victoryTimer > 2.5f) {
        if (currentLevel < 3) SwitchToLevel(currentLevel + 1);
        else state = STATE_MENU;
        state = STATE_PLAYING;
    }
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)) {
        if (currentLevel < 3) { SwitchToLevel(currentLevel + 1); state = STATE_PLAYING; }
        else state = STATE_MENU;
    }
}

void Game::UpdatePlaying() {
    float dt = GetFrameTime();
    timeElapsed += dt;
    ProcessNetworkEvents();   // 处理网络事件

    if (IsKeyPressed(KEY_P)) { state = STATE_PAUSED; return; }
    if (IsKeyPressed(KEY_W)) {
        for (auto& b : bricks) if (b.active) { b.active = false; SpawnBrickExplosion(b); }
        TriggerVictory();
        return;
    }

    // 玩家输入
    if (netRole == ROLE_OFFLINE || myPlayerIndex == 0) {
    if (IsKeyDown(KEY_LEFT)) paddles[0].x -= 600 * dt;
    if (IsKeyDown(KEY_RIGHT)) paddles[0].x += 600 * dt;
    paddles[0].x = Clamp(paddles[0].x, 0.0f, screenWidth/2.0f - paddles[0].width);
}
if (netRole != ROLE_OFFLINE && myPlayerIndex == 1) {
    if (IsKeyDown(KEY_LEFT)) paddles[1].x -= 600 * dt;
    if (IsKeyDown(KEY_RIGHT)) paddles[1].x += 600 * dt;
    paddles[1].x = Clamp(paddles[1].x, screenWidth/2.0f, screenWidth - paddles[1].width);
}

    // 定期发送网络数据
    netSendTimer += dt;
    if (netSendTimer >= NET_SEND_INTERVAL) {
        netSendTimer -= NET_SEND_INTERVAL;
        SendPaddlePosition();
        if (netRole == ROLE_HOST) SendBallSync();
    }

    // 权威逻辑（主机或离线）
    if (netRole == ROLE_OFFLINE || netRole == ROLE_HOST) {
        UpdateBalls(dt);
        UpdateFallingPowerUps(dt);
        UpdateActivePowerUps(dt);
    }

    UpdateParticles(dt);

    // 检查胜利
    bool allClear = true;
    for (auto& b : bricks) if (b.active) allClear = false;
    if (allClear && state == STATE_PLAYING) TriggerVictory();

    // 球轨迹更新
    for (size_t i = 0; i < balls.size(); i++) {
        if (ballTrails.size() <= i) ballTrails.push_back({});
        if (ballTrails[i].size() >= (size_t)maxTrailLength) ballTrails[i].erase(ballTrails[i].begin());
        ballTrails[i].push_back(balls[i]);
    }
}

// ==================== 物理与碰撞 ====================
void Game::UpdateBalls(float dt) {
    StickyPaddleEffect* stickyEffect = nullptr;
    for (auto& eff : activePowerUps) {
        if (auto* s = dynamic_cast<StickyPaddleEffect*>(eff.get())) {
            stickyEffect = s;
            break;
        }
    }

    for (size_t i = 0; i < balls.size(); i++) {
        bool stuck = false;
        if (stickyEffect && stickyEffect->IsSticky() && i < stickyEffect->GetStuckFlags().size()) {
            stuck = stickyEffect->GetStuckFlags()[i];
        }
        if (stuck) continue;

        balls[i].x += ballDirs[i].x * dt * 60.0f;
        balls[i].y += ballDirs[i].y * dt * 60.0f;

        // 边界
        if (balls[i].x < 10 || balls[i].x > screenWidth - 10) {
            ballDirs[i].x *= -1;
            SpawnCollisionSpark(balls[i], { (balls[i].x < 10 ? 1.0f : -1.0f), 0 });
        }
        if (balls[i].y < 10) {
            ballDirs[i].y *= -1;
            SpawnCollisionSpark(balls[i], { 0, 1.0f });
        }

        // 挡板碰撞
        for (int pIdx = 0; pIdx < 2; pIdx++) {
            if (netRole == ROLE_OFFLINE && pIdx == 1) continue;
            if (CheckCollisionCircleRec(balls[i], 10, paddles[pIdx])) {
                ballDirs[i].y = -fabsf(ballDirs[i].y);
                float hitPos = (balls[i].x - (paddles[pIdx].x + paddles[pIdx].width/2)) / (paddles[pIdx].width/2);
                ballDirs[i].x = hitPos * ballSpeed * 0.9f;
                Vector2 norm = Vector2Normalize(ballDirs[i]);
                ballDirs[i] = Vector2Scale(norm, ballSpeed);
                for (int s = 0; s < 8; s++) {
                    Particle p;
                    p.pos = { balls[i].x, paddles[pIdx].y };
                    p.vel = { (float)GetRandomValue(-3,3)/1.0f, (pIdx == 0 ? -(float)GetRandomValue(2,5) : (float)GetRandomValue(2,5))/1.0f };
                    p.color = YELLOW; p.life = 0.4f; p.size = 2.5f; p.useGravity = true;
                    particles.push_back(p);
                }
                break;
            }
        }

        CheckBrickCollisions((int)i);

        if (balls[i].y > screenHeight + 10) {
            balls.erase(balls.begin() + i);
            ballDirs.erase(ballDirs.begin() + i);
            if (i < ballTrails.size()) ballTrails.erase(ballTrails.begin() + i);
            i--;
        }
    }

    if (balls.empty()) {
        lives--;
        if (lives <= 0) state = STATE_GAMEOVER;
        else {
            balls.push_back({ (float)screenWidth/2.0f, (float)screenHeight/2.0f });
            ballDirs.push_back({ 0, -ballSpeed });
            ballTrails.push_back({});
            for (auto& eff : activePowerUps) {
                if (auto* s = dynamic_cast<StickyPaddleEffect*>(eff.get()))
                    s->GetStuckFlags().clear();
            }
        }
    }
}

void Game::CheckBrickCollisions(int ballIndex) {
    Vector2& ballPos = balls[ballIndex];
    Vector2& ballDir = ballDirs[ballIndex];
    for (size_t idx = 0; idx < bricks.size(); idx++) {
        Brick& b = bricks[idx];
        if (!b.active) continue;
        if (CheckCollisionCircleRec(ballPos, 10, b.rect)) {
            b.active = false;
            SpawnBrickExplosion(b);
            ballDir.y *= -1;
            if (b.type == BRICK_NORMAL)
                score += 10 * scoreMultiplier;
            else {
                SpawnPowerUp({ b.rect.x + b.rect.width/2, b.rect.y + b.rect.height/2 }, b.powerUpType);
                score += 5 * scoreMultiplier;
            }
            if (netRole == ROLE_HOST) SendBrickDestroyed((int)idx);
            break;
        }
    }
}

void Game::SpawnBrickExplosion(Brick& brick) {
    Color base = brick.color;
    Vector2 center = { brick.rect.x + brick.rect.width/2, brick.rect.y + brick.rect.height/2 };
    for (int i = 0; i < 30; i++) {
        Particle p; p.pos = center;
        float theta = (float)GetRandomValue(0, 360) * DEG2RAD;
        float phi = (float)GetRandomValue(0, 360) * DEG2RAD;
        Vector3 dir3 = { cosf(theta)*sinf(phi), sinf(theta)*sinf(phi), cosf(phi) };
        Vector2 dir = { dir3.x, dir3.y };
        float speed = GetRandomValue(80, 220) / 30.0f;
        p.vel = Vector2Scale(Vector2Normalize(dir), speed);
        p.vel.y -= 1.0f;
        float brightness = GetRandomValue(-20, 20) / 100.0f;
        p.color = {
            (unsigned char)Clamp((float)base.r + brightness * 255.0f, 0.0f, 255.0f),
            (unsigned char)Clamp((float)base.g + brightness * 255.0f, 0.0f, 255.0f),
            (unsigned char)Clamp((float)base.b + brightness * 255.0f, 0.0f, 255.0f),
            base.a
        };
        p.life = 1.2f; p.size = GetRandomValue(3, 8) / 1.5f; p.useGravity = true;
        particles.push_back(p);
    }
}

void Game::SpawnCollisionSpark(Vector2 pos, Vector2 normal) {
    for (int i = 0; i < 6; i++) {
        Particle p; p.pos = pos;
        p.vel = { normal.x * 3 + GetRandomValue(-2,2)/1.0f, normal.y * 3 + GetRandomValue(-2,2)/1.0f };
        p.color = WHITE; p.life = 0.3f; p.size = 3.0f; p.useGravity = false;
        particles.push_back(p);
    }
}

void Game::SpawnPowerUp(Vector2 pos, PowerUpType type) {
    FallingPowerUp f;
    f.pos = pos;
    f.vel = { 0, 80 };
    f.type = type;
    f.radius = 15;
    f.glowTimer = 0;
    f.active = true;
    fallingPowerUps.push_back(f);
}

void Game::UpdateFallingPowerUps(float dt) {
    for (auto& f : fallingPowerUps) {
        f.pos.y += f.vel.y * dt;
        f.glowTimer += dt * 5;
    }
    CheckPowerUpCollisions();
    fallingPowerUps.erase(std::remove_if(fallingPowerUps.begin(), fallingPowerUps.end(),
        [](const FallingPowerUp& f) { return !f.active || f.pos.y > 650; }), fallingPowerUps.end());
}

void Game::CheckPowerUpCollisions() {
    for (auto& f : fallingPowerUps) {
        if (!f.active) continue;
        for (int pIdx = 0; pIdx < 2; pIdx++) {
            if (netRole == ROLE_OFFLINE && pIdx == 1) continue;
            if (CheckCollisionCircleRec(f.pos, f.radius, paddles[pIdx])) {
                f.active = false;
                ApplyPowerUp(f.type);
                if (netRole == ROLE_HOST) SendPowerUpCollected(f.type);
                for (int i = 0; i < 10; i++) {
                    Particle p; p.pos = f.pos;
                    p.vel = { (float)GetRandomValue(-3,3)/1.0f, (float)GetRandomValue(-3,0)/1.0f };
                    p.color = GetPowerUpColor(f.type); p.life = 0.5f; p.size = 3; p.useGravity = true;
                    particles.push_back(p);
                }
                break;
            }
        }
    }
}

void Game::ApplyPowerUp(PowerUpType type) {
    std::unique_ptr<PowerUpEffect> effect;
    float dur = durations[type];
    switch (type) {
        case PowerUpType::PADDLE_EXTEND: effect = std::make_unique<PaddleExtendEffect>(dur); break;
        case PowerUpType::SLOW_BALL: effect = std::make_unique<SlowBallEffect>(dur); break;
        case PowerUpType::EXTRA_LIFE: effect = std::make_unique<ExtraLifeEffect>(0); break;
        case PowerUpType::MULTI_BALL: effect = std::make_unique<MultiBallEffect>(0); break;
        case PowerUpType::STICKY_PADDLE: effect = std::make_unique<StickyPaddleEffect>(dur); break;
        case PowerUpType::DOUBLE_SCORE: effect = std::make_unique<DoubleScoreEffect>(dur); break;
        case PowerUpType::GOLD_SCORE: effect = std::make_unique<GoldScoreEffect>(0); break;
    }
    bool stacked = false;
    for (auto& e : activePowerUps) {
        if (e->GetType() == type) {
            e->Stack(effect.get());
            stacked = true;
            break;
        }
    }
    if (!stacked) {
        effect->Apply(this);
        activePowerUps.push_back(std::move(effect));
    }
}

void Game::UpdateActivePowerUps(float dt) {
    for (auto it = activePowerUps.begin(); it != activePowerUps.end(); ) {
        (*it)->Update(this, dt);
        if ((*it)->IsFinished()) {
            (*it)->Remove(this);
            it = activePowerUps.erase(it);
        } else ++it;
    }
}

void Game::UpdateParticles(float dt) {
    for (auto& p : particles) {
        p.pos.x += p.vel.x * dt * 40.0f;
        p.pos.y += p.vel.y * dt * 40.0f;
        p.life -= dt;
        if (p.useGravity) p.vel.y += 60.0f * dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
        [](const Particle& p) { return p.life <= 0; }), particles.end());
}

// ==================== 绘制 ====================
void Game::Draw() {
    BeginDrawing();
    ClearBackground(BLACK);
    switch(state) {
        case STATE_MENU: DrawMenu(); break;
        case STATE_NET_MENU: DrawNetMenu(); break;
        case STATE_PLAYING: DrawPlaying(); break;
        case STATE_PAUSED: DrawPaused(); break;
        case STATE_GAMEOVER: DrawGameOver(); break;
        case STATE_VICTORY: DrawVictory(); break;
    }
    EndDrawing();
}

void Game::DrawMenu() {
    DrawText("BREAKOUT DELUXE", 220, 150, 30, WHITE);
    DrawText("Press SPACE for Multiplayer", 200, 210, 20, LIGHTGRAY);
    DrawText("Press 1,2,3 for Offline Levels", 210, 250, 20, LIGHTGRAY);
    DrawText("Level 1: Easy | Level 2: Medium | Level 3: Hard", 190, 290, 18, GRAY);
    DrawText("In-game: P-pause, W-win instantly", 240, 340, 16, GRAY);
}

void Game::DrawNetMenu() {
    DrawText("MULTIPLAYER", 280, 100, 30, WHITE);
    DrawText("Press H to Host a game", 250, 200, 20, LIGHTGRAY);
    DrawText("Press C to Connect to host (127.0.0.1)", 180, 250, 20, LIGHTGRAY);
    DrawText("Press ESC to go back", 250, 300, 20, GRAY);
    if (connected) DrawText("Connected!", 350, 400, 20, GREEN);
}

void Game::DrawPaused() {
    DrawText("PAUSED", 330, 250, 30, YELLOW);
    DrawText("Press P to Resume", 270, 300, 20, LIGHTGRAY);
}

void Game::DrawGameOver() {
    DrawText("GAME OVER", 280, 250, 30, RED);
    DrawText("Press R to Restart", 250, 300, 20, LIGHTGRAY);
}

void Game::DrawVictory() {
    ClearBackground(BLACK);
    if (((int)(victoryTimer * 10)) % 2 == 0) ClearBackground(DARKGREEN);
    const char* msg = "VICTORY!";
    int fontSize = 60 + (int)(sin(victoryTimer * 10) * 10);
    Vector2 textSize = MeasureTextEx(GetFontDefault(), msg, (float)fontSize, 2);
    DrawTextPro(GetFontDefault(), msg,
                { screenWidth/2.0f, screenHeight/2.0f - 20 },
                { textSize.x/2, textSize.y/2 },
                sin(victoryTimer * 2) * 5, fontSize, 2, GOLD);
    DrawText(TextFormat("Level %d Complete!", currentLevel), 250, 400, 25, WHITE);
    for (auto& p : particles) DrawCircleV(p.pos, p.size, Fade(p.color, p.life));
}

void Game::DrawPlaying() {
    Color p1Color = (netRole == ROLE_OFFLINE || myPlayerIndex == 0) ? WHITE : GRAY;
    Color p2Color = (netRole != ROLE_OFFLINE) ? ((myPlayerIndex == 1) ? WHITE : GRAY) : BLANK;
    DrawRectangleRec(paddles[0], p1Color);
    if (netRole != ROLE_OFFLINE) DrawRectangleRec(paddles[1], p2Color);

    for (size_t i = 0; i < ballTrails.size(); i++) {
        for (size_t j = 0; j < ballTrails[i].size(); j++) {
            float alpha = (float)j / (float)ballTrails[i].size() * 0.6f;
            DrawCircleV(ballTrails[i][j], 10 * (0.5f + alpha*0.5f), Fade(WHITE, alpha));
        }
    }
    for (auto& ball : balls) {
        DrawCircleV(ball, 10, WHITE);
        DrawCircleV(ball, 12, Fade(SKYBLUE, 0.3f));
    }

    for (auto& b : bricks) {
        if (b.active) {
            DrawRectangleRec(b.rect, b.color);
            DrawRectangleLinesEx(b.rect, 1, Fade(WHITE, 0.5f));
        }
    }

    for (auto& p : particles) DrawCircleV(p.pos, p.size, Fade(p.color, p.life));

    for (auto& f : fallingPowerUps) {
        Color c = GetPowerUpColor(f.type);
        float glow = sinf(f.glowTimer) * 0.4f + 0.6f;
        DrawCircleV(f.pos, f.radius + 6, Fade(c, 0.2f * glow));
        DrawPowerUpIcon(f.type, f.pos, f.radius, c);
    }

    DrawText(TextFormat("Score: %d", score), 10, 10, 20, LIGHTGRAY);
    DrawText(TextFormat("Lives: %d", lives), 10, 35, 20, LIGHTGRAY);
    DrawText(TextFormat("Level: %d", currentLevel), 10, 60, 20, LIGHTGRAY);
    if (scoreMultiplier > 1) DrawText(TextFormat("x%d", scoreMultiplier), 150, 10, 20, GOLD);

    int yOff = 90;
    for (auto& eff : activePowerUps) {
        if (!eff->IsFinished()) {
            DrawText(TextFormat("%s: %.1fs", GetPowerUpName(eff->GetType()), eff->GetRemainingTime()),
                     10, yOff, 18, GetPowerUpColor(eff->GetType()));
            yOff += 20;
        }
    }
    DrawText("Press W to win instantly", screenWidth - 220, 10, 16, GRAY);
}

// ==================== 颜色与图标辅助 ====================
Color Game::GetBrickColor(BrickType type, PowerUpType ptype) {
    if (type == BRICK_POWERUP) return GetPowerUpColor(ptype);
    return RED;
}

Color Game::GetPowerUpColor(PowerUpType type) {
    switch(type) {
        case PowerUpType::PADDLE_EXTEND: return BLUE;
        case PowerUpType::SLOW_BALL: return SKYBLUE;
        case PowerUpType::EXTRA_LIFE: return GREEN;
        case PowerUpType::MULTI_BALL: return ORANGE;
        case PowerUpType::STICKY_PADDLE: return PINK;
        case PowerUpType::DOUBLE_SCORE: return GOLD;
        case PowerUpType::GOLD_SCORE: return YELLOW;
        default: return WHITE;
    }
}

void Game::DrawPowerUpIcon(PowerUpType type, Vector2 center, float radius, Color color) {
    switch(type) {
        case PowerUpType::PADDLE_EXTEND:
            DrawRectangle((int)(center.x - radius*0.7f), (int)(center.y - radius*0.4f), (int)(radius*1.4f), (int)(radius*0.8f), color);
            DrawRectangleLines((int)(center.x - radius*0.7f), (int)(center.y - radius*0.4f), (int)(radius*1.4f), (int)(radius*0.8f), BLACK);
            break;
        case PowerUpType::SLOW_BALL:
            DrawCircle((int)(center.x - radius*0.3f), (int)center.y, radius*0.6f, color);
            DrawCircleLines((int)(center.x - radius*0.3f), (int)center.y, (int)(radius*0.6f), BLACK);
            DrawLine((int)(center.x + radius*0.3f), (int)center.y, (int)(center.x + radius*0.7f), (int)center.y, color);
            break;
        case PowerUpType::EXTRA_LIFE:
            DrawPoly(center, 5, radius*0.8f, 0, color);
            break;
        case PowerUpType::MULTI_BALL:
            DrawCircle((int)(center.x - radius*0.4f), (int)center.y, radius*0.4f, color);
            DrawCircle((int)(center.x + radius*0.4f), (int)center.y, radius*0.4f, color);
            DrawCircle((int)center.x, (int)(center.y - radius*0.4f), radius*0.4f, color);
            break;
        case PowerUpType::STICKY_PADDLE:
            DrawRectangle((int)(center.x - radius*0.6f), (int)(center.y - radius*0.6f), (int)(radius*0.4f), (int)(radius*0.6f), color);
            DrawRectangle((int)center.x, (int)(center.y - radius*0.6f), (int)(radius*0.4f), (int)(radius*0.6f), color);
            DrawRectangle((int)(center.x + radius*0.4f), (int)(center.y - radius*0.3f), (int)(radius*0.4f), (int)(radius*0.5f), color);
            break;
        case PowerUpType::DOUBLE_SCORE: {
            const char* text = "x2";
            int fontSize = (int)radius;
            int textWidth = MeasureText(text, fontSize);
            DrawText(text, (int)(center.x - textWidth/2), (int)(center.y - fontSize/2), fontSize, color);
            break;
        }
        case PowerUpType::GOLD_SCORE:
            DrawPoly(center, 5, radius*0.8f, 0, color);
            break;
        default: break;
    }
}