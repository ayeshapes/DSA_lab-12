#include "raylib.h"
#include "ui.hpp"

int main() {
    InitWindow(relay::windowWidth, relay::windowHeight, "Core Relay");
    SetTargetFPS(60);

    relay::Game game;
    relay::UiState ui;
    while (!WindowShouldClose()) {
        BeginDrawing();
        relay::uiFrame(game, ui);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
