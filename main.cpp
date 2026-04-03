#include "raylib.h"
#include "Game.h"

int main() {
    InitWindow(800, 600, "Breakout");
    SetTargetFPS(60);

    Game game;
    game.Init();

    while (!WindowShouldClose()) {
        game.Update();
        game.Draw();
    }

    CloseWindow();
    return 0;
}