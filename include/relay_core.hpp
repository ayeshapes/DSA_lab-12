#pragma once

// Core Relay simulation core. Independent of raylib so the console checks and
// the window can both call it.

#include "relay_support.hpp"

#include <array>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace relay {

// ===================== Task 1: board and BFS routing =====================

enum class Robot { Engineer = 0, Scout = 1, Runner = 2 };
inline constexpr int robotCount = 3;

const char* robotName(Robot robot);
Cell startOf(const Level& level, Robot robot);

// Terrain only: '#' wall, '.' walkable. Plates, switches, the gate, the core
// and the exit are stored as positions in Level, so they stay visible after a
// robot leaves them. Dimensions come from the terrain itself.
using Terrain = std::vector<std::string>;

int rowCount(const Terrain& terrain);
int colCount(const Terrain& terrain);
bool inBounds(const Terrain& terrain, Cell cell);
bool isFloor(const Terrain& terrain, Cell cell); // in bounds and not a wall

std::string cellName(Cell cell);                    // {2, 1} -> "B3"
std::optional<Cell> parseCell(const std::string& name); // "B3" -> {2, 1}

// BFS route from start to goal, neighbours examined up, right, down, left.
// The result omits the start tile. An empty vector means start == goal (zero
// moves). std::nullopt means the goal is out of bounds, a wall, or unreachable.
// `blocked` is treated as a wall (used to close the gate during generation).
// The gate is walkable and moving occupants are ignored while planning.
std::optional<std::vector<Cell>> findPath(
    const Terrain& terrain, Cell start, Cell goal,
    std::optional<Cell> blocked = std::nullopt);
std::optional<std::vector<Cell>> findPath(const Level& level, Cell start, Cell goal);

// Every floor tile reachable from start (including start), in BFS order.
std::vector<Cell> reachableCells(
    const Terrain& terrain, Cell start, std::optional<Cell> blocked = std::nullopt);

} // namespace relay
