// Raylib warm-up: 5 x 5 practice grid, tile selection and a tick counter with
// Run / Pause / Step. Not part of the game; it only practises the input and
// timing pattern that Tasks 7-9 reuse.
#include "raylib.h"

int main() {
    InitWindow(960, 640, "Core Relay warm-up");
    SetTargetFPS(60);

    const int tile = 80, originX = 60, originY = 100, size = 5;
    int tick = 0;
    bool running = false;
    double timer = 0.0;
    int selRow = -1, selCol = -1;
    const Rectangle runBtn{520, 100, 100, 36}, pauseBtn{630, 100, 100, 36}, stepBtn{740, 100, 100, 36};

    while (!WindowShouldClose()) {
        // ---- input ----
        const Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const float dx = mouse.x - originX, dy = mouse.y - originY;
            if (dx >= 0 && dy >= 0 && dx < size * tile && dy < size * tile) { // inside the board only
                selCol = static_cast<int>(dx / tile);
                selRow = static_cast<int>(dy / tile);
            } else if (CheckCollisionPointRec(mouse, runBtn)) {
                running = true;
            } else if (CheckCollisionPointRec(mouse, pauseBtn)) {
                running = false;
            } else if (CheckCollisionPointRec(mouse, stepBtn) && !running) {
                ++tick;
            }
        }

        // ---- update ----
        if (running) {
            timer += GetFrameTime();
            while (timer >= 0.5) { // one tick per 0.5 s
                ++tick;
                timer -= 0.5;
            }
        }

        // ---- draw ----
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Raylib warm-up", 60, 30, 28, DARKGRAY);
        for (int r = 0; r < size; ++r) {
            for (int c = 0; c < size; ++c) {
                const bool selected = r == selRow && c == selCol;
                DrawRectangle(originX + c * tile, originY + r * tile, tile - 2, tile - 2,
                              selected ? GOLD : LIGHTGRAY);
            }
        }
        DrawText(TextFormat("Tick %d", tick), 520, 170, 36, DARKGRAY);
        if (selRow >= 0) DrawText(TextFormat("Selected: row %d, column %d", selRow, selCol), 520, 220, 20, DARKGRAY);
        DrawRectangleRec(runBtn, running ? GREEN : LIGHTGRAY);
        DrawRectangleRec(pauseBtn, running ? LIGHTGRAY : ORANGE);
        DrawRectangleRec(stepBtn, LIGHTGRAY);
        DrawText("Run", 552, 110, 20, BLACK);
        DrawText("Pause", 654, 110, 20, BLACK);
        DrawText("Step", 774, 110, 20, BLACK);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
