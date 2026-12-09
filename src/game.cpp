#include "game.hpp"

#include <cmath>
#include <iostream>

namespace relay {

Game::Game() : level_(trainingLevel()), sim_(level_)
    , editor_(level_)
{
    loadFixed();
}

// ============================ Task 7: maps ============================

void Game::installLevel(const Level& level, MapSource source, const Plans* replay) {
    level_ = level;
    source_ = source;
    sim_ = Simulation(level_);          // tick 0, initial positions
    hasReplay_ = replay != nullptr;
    replay_ = replay ? *replay : Plans{};
    previewing_ = false;
    editor_ = PlanEditor(level_);       // switching levels clears the old plans
    selected_.reset();
}

void Game::loadFixed() {
    installLevel(trainingLevel(), MapSource::Fixed, nullptr);
    seed_ = 0;
    attempt_ = 0;
    status_ = "Fixed training map loaded (5 x 5).";
}

bool Game::generate(unsigned seed) {
    const GeneratedLevel g = generateLevel(seed);
    std::cout << g.message << '\n'; // seed and accepted attempt number on the console too
    if (!g.ok) {
        loadFixed();
        status_ = g.message;
        seed_ = seed;
        return false;
    }
    installLevel(g.level, MapSource::Generated, &g.winningPlan);
    seed_ = seed;
    attempt_ = g.attempt;
    status_ = g.message;
    return true;
}

void Game::previewStep() {
    if (!previewing_) {
        sim_.start(hasReplay_ ? replay_ : trainingPlan());
        previewing_ = true;
    }
    sim_.stepTick();
}

void Game::previewReset() {
    sim_.reset();
    previewing_ = false;
}

// ============================ Task 8: planning ============================

std::optional<Cell> pixelToCell(float x, float y, float originX, float originY,
                                float tileSize, int rows, int cols) {
    const float dx = x - originX;
    const float dy = y - originY;
    if (dx < 0.0f || dy < 0.0f) return std::nullopt;
    const int col = static_cast<int>(std::floor(dx / tileSize));
    const int row = static_cast<int>(std::floor(dy / tileSize));
    if (row < 0 || row >= rows || col < 0 || col >= cols) return std::nullopt;
    return Cell{row, col};
}

std::optional<Robot> Game::robotAt(Cell cell) const {
    for (int i = 0; i < robotCount; ++i) {
        const Robot robot = static_cast<Robot>(i);
        if (sim_.position(robot) == cell) return robot;
    }
    return std::nullopt;
}

void Game::select(Robot robot) {
    selected_ = robot;
    status_ = std::string(robotName(robot)) + " selected. Click a tile to add a route.";
}

void Game::deselect() {
    selected_.reset();
}

void Game::clickCell(Cell cell, bool forceDestination) {
    const std::optional<Robot> there = robotAt(cell);
    if (!forceDestination && there && (!selected_ || *there != *selected_)) {
        select(*there);
        return;
    }
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return;
    }
    planDestination(cell);
}

bool Game::planDestination(Cell destination) {
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return false;
    }
    const Robot robot = *selected_;
    const std::string who = robotName(robot);
    if (!inBounds(level_.terrain, destination)) {
        status_ = "Destination is outside the board. Plan unchanged.";
        return false;
    }
    if (!isFloor(level_.terrain, destination)) {
        status_ = who + ": " + cellName(destination) + " is a wall. Plan unchanged.";
        return false;
    }
    const std::size_t before = editor_.commands(robot).size();
    if (!editor_.appendDestination(robot, destination)) {
        status_ = who + ": " + cellName(destination) + " is unreachable. Plan unchanged.";
        return false;
    }
    const std::size_t added = editor_.commands(robot).size() - before;
    status_ = who + ": +" + std::to_string(added) + (added == 1 ? " move" : " moves") +
              " to " + cellName(destination) + ".";
    return true;
}

bool Game::addWait() {
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return false;
    }
    editor_.appendWait(*selected_);
    status_ = std::string(robotName(*selected_)) + ": Wait added.";
    return true;
}

bool Game::clearPlan() {
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return false;
    }
    editor_.clear(*selected_);
    status_ = std::string(robotName(*selected_)) + ": plan cleared.";
    return true;
}

bool Game::loadReplayPlan() {
    if (!hasReplay_) {
        status_ = "No validated replay: generate a map first.";
        return false;
    }
    editor_ = PlanEditor(level_, replay_);
    status_ = "Validated winning replay loaded into the plans.";
    return true;
}


} // namespace relay
