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
    editor_ = PlanEditor(level_);       // switching levels clears the old plans
    selected_.reset();
    mode_ = Mode::Planning;
    clock_ = 0.0;
    events_.clear();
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
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return;
    }
    selected_ = robot;
    status_ = std::string(robotName(robot)) + " selected. Click a tile to add a route.";
}

void Game::deselect() {
    selected_.reset();
}

void Game::clickCell(Cell cell, bool forceDestination) {
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return;
    }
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
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return false;
    }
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
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return false;
    }
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return false;
    }
    editor_.appendWait(*selected_);
    status_ = std::string(robotName(*selected_)) + ": Wait added.";
    return true;
}

bool Game::clearPlan() {
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return false;
    }
    if (!selected_) {
        status_ = "Select a robot first (click it).";
        return false;
    }
    editor_.clear(*selected_);
    status_ = std::string(robotName(*selected_)) + ": plan cleared.";
    return true;
}

bool Game::loadReplayPlan() {
    if (!canEdit()) {
        status_ = "Press Reset to edit the plans.";
        return false;
    }
    if (!hasReplay_) {
        status_ = "No validated replay: generate a map first.";
        return false;
    }
    editor_ = PlanEditor(level_, replay_);
    status_ = "Validated winning replay loaded into the plans.";
    return true;
}

// ============================ Task 9: playback ============================

const char* modeName(Mode mode) {
    switch (mode) {
        case Mode::Planning: return "Planning";
        case Mode::Running: return "Running";
        case Mode::Paused: return "Paused";
        case Mode::Finished: return "Finished";
    }
    return "?";
}

void Game::beginRun() {
    sim_.start(editor_.plans()); // copy the editable lists into the FIFO queues
    events_.clear();
    clock_ = 0.0;
}

void Game::run() {
    if (mode_ == Mode::Running || mode_ == Mode::Finished) return;
    if (mode_ == Mode::Planning) beginRun(); // Paused resumes with the current queues
    mode_ = Mode::Running;
    selected_.reset();
    status_ = "Running.";
}

void Game::pause() {
    if (mode_ != Mode::Running) return;
    mode_ = Mode::Paused;
    status_ = "Paused. Step advances one tick; Run resumes.";
}

void Game::step() {
    if (mode_ == Mode::Running || mode_ == Mode::Finished) return;
    if (mode_ == Mode::Planning) {
        beginRun();
        selected_.reset();
    }
    advance();
    if (mode_ != Mode::Finished) {
        mode_ = Mode::Paused;
        status_ = "Stepped one tick.";
    }
}

void Game::reset() {
    sim_.reset();                // initial level, tick 0, empty history and queues
    mode_ = Mode::Planning;      // editable plans are untouched
    clock_ = 0.0;
    events_.clear();
    status_ = "Reset. Edit the plans or press Run.";
}

void Game::update(double seconds) {
    if (mode_ != Mode::Running) return; // Pause freezes the clock
    clock_ += seconds;
    while (clock_ >= tickSeconds && mode_ == Mode::Running) {
        clock_ -= tickSeconds;
        advance();
    }
}

void Game::advance() {
    const ReplayResult result = sim_.stepTick();
    recordEvents(sim_.history().back());
    if (result != ReplayResult::Running) {
        mode_ = Mode::Finished; // stop advancing on victory or timeout
        status_ = result == ReplayResult::Delivered ? "Mission complete: core delivered."
                                                    : "Deadline reached: core not delivered.";
    }
}

void Game::recordEvents(const TickLog& log) {
    const auto& history = sim_.history();
    const bool wasOpen = history.size() > 1 ? history[history.size() - 2].gateOpen : false;
    const bool hadCore = history.size() > 1 ? history[history.size() - 2].hasCore : false;
    const bool wasFrozen = history.size() > 1 ? history[history.size() - 2].cartFrozen : false;
    auto add = [&](const std::string& text) {
        events_.push_back({log.tick, "Tick " + std::to_string(log.tick) + " | " + text});
    };

    if (log.gateOpen != wasOpen) add(log.gateOpen ? "Engineer on plate: gate opens"
                                                  : "Engineer left plate: gate closes");
    if (log.cartFrozen && !wasFrozen) add("Scout on switch: cart frozen at " + cellName(log.cart));
    if (log.hasCore && !hadCore) add("Runner collects the core at " + cellName(log.positions[2]));
    for (const ActionRecord& a : log.actions) {
        if (a.kind != ActionKind::Blocked) continue;
        const bool byObstacle = a.reason == "closed gate" || a.reason == "wall";
        add(std::string(robotName(a.robot)) + " at " + cellName(a.from) + " | " +
            cellName(a.target) + (byObstacle ? " blocked by " : " blocked: ") + a.reason +
            " | Move retained");
    }
    if (log.result == ReplayResult::Delivered) {
        add("Runner delivers the core at " + cellName(log.positions[2]));
    } else if (log.result == ReplayResult::Failed) {
        add("Deadline reached, core not delivered");
    }
}

std::string Game::nextCommand(Robot robot) const {
    if (mode_ == Mode::Planning) { // nothing queued yet: the front of the editable list
        const auto& list = editor_.commands(robot);
        if (list.empty()) return "-";
        return list.front() ? cellName(*list.front()) : "Wait";
    }
    const CommandQueue& q = sim_.queue(robot);
    if (q.empty()) return "-";
    return q.front() ? cellName(*q.front()) : "Wait";
}

std::vector<ActionRecord> Game::blockedLastTick() const {
    std::vector<ActionRecord> blocked;
    if (mode_ == Mode::Planning || sim_.history().empty()) return blocked;
    for (const ActionRecord& a : sim_.history().back().actions) {
        if (a.kind == ActionKind::Blocked) blocked.push_back(a);
    }
    return blocked;
}

} // namespace relay
