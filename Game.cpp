#include "Game.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <fstream>

// ===== JSON 安全读取 =====
void Game::LoadConfig() {
    std::ifstream file("config.json");
    if (!file.is_open() || file.peek() == std::ifstream::traits_type::eof()) {
        paddleWidth = 100;
        ballSpeed = 5;
        lives = 3;
        return;
    }

    json j;
    file >> j;

    paddleWidth = j.value("paddle_width", 100.0f);
    ballSpeed = j.value("ball_speed", 5.0f);
    lives = j.value("lives", 3);
}

void Game::LoadLevel(int level) {
    std::ifstream file("level" + std::to_string(level) + ".json");
    if (!file.is_open() || file.peek() == std::ifstream::traits_type::eof()) {
        paddleWidth = 100;
        ballSpeed = 5;
        return;
    }

    json j;
    file >> j;

    paddleWidth = j.value("paddle_width", paddleWidth);
    ballSpeed = j.value("ball_speed", ballSpeed);
}

// ===== 颜色 =====
Color Game::GetBrickColor(BrickType type) const { // ✅ 加 const
    switch(type){
        case NORMAL: return RED;
        case DOUBLE_SCORE: return YELLOW;
        case EXTRA_BALL: return GREEN;
        case WIDER_PADDLE: return BLUE;
        case GOLD_BRICK: return GOLD;
        default: return WHITE;
    }
}

// ===== 初始化 =====
void Game::Init() {
    LoadConfig();
    LoadLevel(currentLevel);

    state = MENU;

    paddle = {350, 550, paddleWidth, paddleHeight};

    balls.clear();
    ballDirs.clear();
    balls.push_back({400, 300});
    ballDirs.push_back({0, -ballSpeed});

    score = 0;
    timeElapsed = 0;

    // 砖块
    bricks.clear();
    for(int i=0;i<6;i++){
        for(int j=0;j<12;j++){
            Brick b;
            b.rect = {float(j*65+40), float(i*30+40), 60, 20};
            b.active = true;

            int t = rand()%10;
            if(t<5) b.type=NORMAL;
            else if(t==5) b.type=DOUBLE_SCORE;
            else if(t==6) b.type=EXTRA_BALL;
            else if(t==7) b.type=WIDER_PADDLE;
            else b.type=GOLD_BRICK;

            bricks.push_back(b);
        }
    }
}

// ===== 主更新 =====
void Game::Update() {
    switch(state){
        case MENU: UpdateMenu(); break;
        case PLAYING: UpdatePlaying(); break;
        case PAUSED: UpdatePaused(); break;
        case GAMEOVER: UpdateGameOver(); break;
    }
}

// ===== 主绘制 =====
void Game::Draw() {
    BeginDrawing();
    ClearBackground(BLACK);

    switch(state){
        case MENU: DrawMenu(); break;
        case PLAYING: DrawPlaying(); break;
        case PAUSED: DrawPaused(); break;
        case GAMEOVER: DrawGameOver(); break;
    }

    EndDrawing();
}

// ===== 状态逻辑 =====
void Game::UpdateMenu() {
    if(IsKeyPressed(KEY_SPACE)) state = PLAYING;
}

void Game::UpdatePaused() {
    if(IsKeyPressed(KEY_P)) state = PLAYING;
}

void Game::UpdateGameOver() {
    if(IsKeyPressed(KEY_R)){
        currentLevel = 1;
        Init();
    }
}

void Game::UpdatePlaying() {
    float dt = GetFrameTime();
    timeElapsed += dt;

    if (IsKeyPressed(KEY_ONE)) { currentLevel = 1; Init(); return; }
    if (IsKeyPressed(KEY_TWO)) { currentLevel = 2; Init(); return; }

    if(IsKeyPressed(KEY_P)) state = PAUSED;

    if(IsKeyDown(KEY_LEFT)) paddle.x -= 400 * dt;
    if(IsKeyDown(KEY_RIGHT)) paddle.x += 400 * dt;
    if(paddle.x < 0) paddle.x = 0;
    if(paddle.x + paddle.width > 800) paddle.x = 800 - paddle.width;

    for(size_t i=0;i<balls.size();i++){
        balls[i].x += ballDirs[i].x;
        balls[i].y += ballDirs[i].y;

        if(balls[i].x<0 || balls[i].x>800) ballDirs[i].x*=-1;
        if(balls[i].y<0) ballDirs[i].y*=-1;

        if(CheckCollisionCircleRec(balls[i],10,paddle)){
            ballDirs[i].y*=-1;
            float hit=(balls[i].x-(paddle.x+paddle.width/2));
            ballDirs[i].x = hit*0.05f;
        }

        for(auto &b:bricks){
            if(b.active && CheckCollisionCircleRec(balls[i],10,b.rect)){
                b.active=false;
                ballDirs[i].y*=-1;

                switch(b.type){
                    case NORMAL: score+=10; break;
                    case DOUBLE_SCORE: score+=20; break;
                    case EXTRA_BALL:
                        balls.push_back(balls[i]);
                        ballDirs.push_back({-ballDirs[i].x,-ballDirs[i].y});
                        break;
                    case WIDER_PADDLE:
                        paddle.width+=40;
                        break;
                    case GOLD_BRICK:
                        score += std::max(0,50-(int)timeElapsed);
                        break;
                }
                break;
            }
        }

        if(balls[i].y>600){
            balls.erase(balls.begin()+i);
            ballDirs.erase(ballDirs.begin()+i);
            i--;
        }
    }

    if(balls.empty()){
        lives--;
        if(lives<=0) state=GAMEOVER;
        else{
            balls.push_back({400,300});
            ballDirs.push_back({0,-ballSpeed});
        }
    }

    bool allClear = true;
    for(auto &b:bricks) if(b.active) allClear=false;
    if(allClear){
        currentLevel++;
        Init();
    }
}

// ===== 绘制 =====
void Game::DrawMenu() {
    DrawText("BREAKOUT GAME", 260, 200, 30, WHITE);
    DrawText("Press SPACE to Start", 250, 260, 20, LIGHTGRAY);
}

void Game::DrawPaused() {
    DrawText("PAUSED", 350, 250, 30, YELLOW);
    DrawText("Press P to Resume", 280, 300, 20, LIGHTGRAY);
}

void Game::DrawGameOver() {
    DrawText("GAME OVER", 300, 250, 30, RED);
    DrawText("Press R to Restart", 260, 300, 20, LIGHTGRAY);
}

void Game::DrawPlaying() {
    DrawRectangleRec(paddle, WHITE);

    for(auto &ball:balls)
        DrawCircleV(ball,10,WHITE);

    for(auto &b:bricks)
        if(b.active)
            DrawRectangleRec(b.rect,GetBrickColor(b.type));

    DrawText("Press 1/2 to Switch Level", 10, 90, 18, GRAY);
    DrawText(TextFormat("Score: %d",score),10,10,20,LIGHTGRAY);
    DrawText(TextFormat("Lives: %d",lives),10,35,20,LIGHTGRAY);
    DrawText(TextFormat("Level: %d",currentLevel),10,60,20,LIGHTGRAY);
}
