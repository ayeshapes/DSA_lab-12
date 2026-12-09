#pragma once

// Game controller shared by the raylib window and the console checks.
// No raylib in here: every rule lives in Simulation / PlanEditor.

#include "generator.hpp"

#include <optional>
#include <string>
#include <vector>

namespace relay {

enum class MapSource { Fixed, Generated };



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
};

} // namespace relay
