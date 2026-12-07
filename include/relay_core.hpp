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

// ============== Task 2: editable plans and FIFO command queues ==============

std::vector<Plans::Command>& commandsOf(Plans& plans, Robot robot);
const std::vector<Plans::Command>& commandsOf(const Plans& plans, Robot robot);

// Editable command list per robot. A Move is a destination cell, a Wait is
// std::nullopt. Every edit that fails leaves the plan unchanged.
class PlanEditor {
public:
    explicit PlanEditor(const Level& level);
    PlanEditor(const Level& level, const Plans& initial); // start from an existing plan

    // Appends the BFS route from the robot's planned endpoint. Returns false
    // (plan untouched) for a wall, out-of-bounds or unreachable target.
    // Selecting the current endpoint succeeds and adds zero moves.
    bool appendDestination(Robot robot, Cell goal);
    void appendWait(Robot robot);   // one idle tick, endpoint unchanged
    void clear(Robot robot);        // only this robot's list
    void clearAll();

    Cell plannedEnd(Robot robot) const; // last Move destination, else the start
    const std::vector<Plans::Command>& commands(Robot robot) const;
    const Plans& plans() const { return plans_; }

private:
    Level level_;
    Plans plans_;
};

using CommandQueue = std::deque<Plans::Command>;

enum class ActionKind { Move, Wait, Idle, Blocked };

struct ActionRecord {
    Robot robot = Robot::Engineer;
    ActionKind kind = ActionKind::Idle;
    Cell from{0, 0};
    Cell target{0, 0};       // attempted destination for Move / Blocked
    std::string reason;      // only for Blocked: "closed gate", "wall", ...
};

class Simulation {
public:
    explicit Simulation(const Level& level);

    // Copies the editable lists into three FIFO queues and restores the
    // initial level state.
    void start(const Plans& plans);
    void reset();

    // Executes the command at the front of one robot's queue:
    //   legal Move   -> move, apply tile effects, pop
    //   blocked Move -> stay, record the reason, keep the Move for a retry
    //   Wait         -> stay one tick, pop
    //   empty queue  -> stay, stays empty
    ActionRecord executeFront(Robot robot);

    bool gateOpen() const;               // Engineer standing on the plate
    Cell position(Robot robot) const;
    Cell cart() const { return cart_; }
    bool cartFrozen() const { return frozen_; }
    bool runnerHasCore() const { return hasCore_; }
    bool delivered() const { return delivered_; }
    const CommandQueue& queue(Robot robot) const;
    const Level& level() const { return level_; }

private:
    std::string blockedReason(Robot robot, Cell target) const;
    void applyTileEffects(Robot robot);

    Level level_;
    std::array<Cell, robotCount> pos_;
    Cell cart_;
    bool frozen_ = false;
    bool hasCore_ = false;
    bool delivered_ = false;
    std::array<CommandQueue, robotCount> queues_;
};

} // namespace relay
