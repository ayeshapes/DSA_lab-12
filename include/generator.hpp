#pragma once

#include "maze.hpp"

#include <random>
#include <string>

namespace relay {

inline constexpr int maxGenerationAttempts = 100;

struct GenerationOptions {
    int maxAttempts = maxGenerationAttempts;
    bool forceReject = false; // test hook: reject every replay to exercise the failure branch
};

// Why one attempt was thrown away (counts over a whole generation call).
struct RejectionStats {
    int routeTooShort = 0;     // fewer than four moves from start to exit
    int coreReachable = 0;     // core still reachable with the gate blocked
    int noPlacement = 0;       // no usable support placement for this maze
    int replayRejected = 0;    // every placement failed the replay check
};

struct GeneratedLevel {
    bool ok = false;
    unsigned seed = 0;
    int attempt = 0;           // accepted attempt number (1-based); attempts used on failure
    int placementsTried = 0;   // support placements replayed over all attempts
    int deliveryTick = 0;      // tick the validated replay delivers on
    Level level;               // winning board when ok, otherwise the fixed training map
    Plans winningPlan;         // validated replay (Engineer holds the plate, Scout waits then switches)
    MazeResult maze;           // maze of the accepted attempt (last attempt on failure)
    RejectionStats rejected;
    std::string message;       // one line for the console / window
};

// Task 6: place objectives on a seeded maze and keep only boards whose
// validated replay delivers by tick 12. One std::mt19937 is seeded from `seed`
// and reused across all attempts. After maxAttempts failures the result is
// not ok, `level` is the fixed training map and `message` says so.
GeneratedLevel generateLevel(unsigned seed, const GenerationOptions& options = {});

// Layout equality used by the "same seed, same build" check.
bool sameLevel(const Level& a, const Level& b);

} // namespace relay
