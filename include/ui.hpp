#pragma once

// raylib front end. All mission rules stay in Game / Simulation; this file only
// draws the state and turns mouse and keyboard input into Game calls.

#include "game.hpp"

#include <string>

namespace relay {

struct UiState {
    std::string seedText = "12345";
    bool seedFocused = false;
};

inline constexpr int windowWidth = 1120;
inline constexpr int windowHeight = 720;

// One frame between BeginDrawing() and EndDrawing(): reads input, then draws.
void uiFrame(Game& game, UiState& ui);

} // namespace relay
