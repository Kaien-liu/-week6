#include "raylib.h"
#include "Game.h"

int main() {
    InitWindow(800, 600, "Breakout - Enhanced");
    SetTargetFPS(60);
    InitAudioDevice();

    Game game;
    game.Init();

    while (!WindowShouldClose()) {
        game.Update();
        game.Draw();
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}