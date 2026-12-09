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

    // Preview only (replaced by the playback controls in Task 9): steps the
    // built-in reference plan so the drawing can show every kind of state.
    void previewStep();
    void previewReset();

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


private:
    void installLevel(const Level& level, MapSource source, const Plans* replay);

    Level level_;
    Simulation sim_;
    MapSource source_ = MapSource::Fixed;
    unsigned seed_ = 0;
    int attempt_ = 0;
    std::string status_;
    Plans replay_;      // validated winning plan of a generated map
    bool hasReplay_ = false;
    bool previewing_ = false;
    PlanEditor editor_;
    std::optional<Robot> selected_;
};

} // namespace relay
