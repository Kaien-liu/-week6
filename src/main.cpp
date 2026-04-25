#include "raylib.h"
#include "Game.h"

int main() {
    InitWindow(800, 600, "Breakout - Online Co-op");
    SetTargetFPS(60);
    InitAudioDevice();

    Game game;
    game.Init();

    while (!WindowShouldClose()) {
        game.Update();
        game.Draw();
    }

    game.Disconnect();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}