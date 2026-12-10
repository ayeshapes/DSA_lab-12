#pragma once

// Game controller shared by the raylib window and the console checks.
// No raylib in here: every rule lives in Simulation / PlanEditor.

#include "generator.hpp"

#include <optional>
#include <string>
#include <vector>

namespace relay {

enum class MapSource { Fixed, Generated };

// Board pixel -> cell. Subtract the board origin, divide by the tile size and
// round down. Returns std::nullopt for any point outside the board.
std::optional<Cell> pixelToCell(float x, float y, float originX, float originY,
                                float tileSize, int rows, int cols);

inline constexpr double tickSeconds = 0.5; // one simulation tick per 0.5 s of running time

enum class Mode { Planning, Running, Paused, Finished };
const char* modeName(Mode mode);

struct GameEvent {
    int tick = 0;
    std::string text; // e.g. "Tick 2 | Runner at B3 | C3 blocked by closed gate | Move retained"
};

class Game {
public:
    Game();

    // ---------------- Task 7: maps ----------------
    void loadFixed();
    // Generates a board from `seed`. On failure the fixed map is loaded, the
    // status line explains it, and false is returned.
    bool generate(unsigned seed);

    const Level& level() const { return level_; }
    const Simulation& sim() const { return sim_; }
    MapSource source() const { return source_; }
    unsigned seed() const { return seed_; }
    int acceptedAttempt() const { return attempt_; }
    const std::string& status() const { return status_; }
    void setStatus(std::string text) { status_ = std::move(text); }


    // ---------------- Task 8: planning ----------------
    const PlanEditor& editor() const { return editor_; }
    std::optional<Robot> selected() const { return selected_; }
    std::optional<Robot> robotAt(Cell cell) const;

    void select(Robot robot);
    void deselect();
    // Click on a board cell. A robot's cell selects it (when nothing is selected,
    // or when it is a different robot); any other cell is a destination for the
    // selected robot. `forceDestination` (Shift+click) never changes the selection.
    void clickCell(Cell cell, bool forceDestination = false);
    bool planDestination(Cell destination); // BFS route from the planned endpoint
    bool addWait();                          // one idle tick for the selected robot
    bool clearPlan();                        // only the selected robot's list
    bool loadReplayPlan();                   // generated maps: the validated winning plan

    // ---------------- Task 9: playback ----------------
    Mode mode() const { return mode_; }
    bool canEdit() const { return mode_ == Mode::Planning; }
    void run();                 // start, or resume with the current queues
    void pause();               // freeze the simulation clock
    void step();                // exactly one tick from Planning or Paused
    void reset();               // back to Planning on the same map, plans kept
    void update(double seconds);// call every frame with GetFrameTime()

    int tick() const { return sim_.tick(); }
    double clock() const { return clock_; }  // seconds accumulated towards the next tick
    std::string nextCommand(Robot robot) const; // "B3", "Wait" or "-"
    const std::vector<GameEvent>& events() const { return events_; }
    // Blocked moves of the most recent tick (to highlight the destination).
    std::vector<ActionRecord> blockedLastTick() const;

private:
    void installLevel(const Level& level, MapSource source, const Plans* replay);
    void advance();                       // one stepTick() + event log
    void recordEvents(const TickLog& log);
    void beginRun();

    Level level_;
    Simulation sim_;
    MapSource source_ = MapSource::Fixed;
    unsigned seed_ = 0;
    int attempt_ = 0;
    std::string status_;
    Plans replay_;      // validated winning plan of a generated map
    bool hasReplay_ = false;
    PlanEditor editor_;
    std::optional<Robot> selected_;
    Mode mode_ = Mode::Planning;
    double clock_ = 0.0;
    std::vector<GameEvent> events_;
};

} // namespace relay
