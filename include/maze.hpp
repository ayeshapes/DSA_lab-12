#pragma once

#include "relay_core.hpp"

#include <random>

namespace relay {

inline constexpr int mazeSize = 7;

struct MazeResult {
    Terrain terrain;          // 7 x 7, '#' wall, '.' floor
    int roomsVisited = 0;
    int passagesCarved = 0;
    int reachableFloor = 0;   // floor tiles reached by BFS from room (1, 1)
    bool valid = false;       // 9 rooms, 8 passages, 17 reachable floor tiles
};

// Task 5: carve a 7 x 7 maze with iterative randomized DFS. The caller owns
// the generator so one std::mt19937 seeded from user input can be reused
// across generation attempts.
MazeResult carveMaze(std::mt19937& rng);

} // namespace relay
