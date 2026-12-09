#include "game.hpp"

#include <cmath>
#include <iostream>

namespace relay {

Game::Game() : level_(trainingLevel()), sim_(level_)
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



} // namespace relay
