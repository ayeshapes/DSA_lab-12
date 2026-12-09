#include "generator.hpp"

#include <algorithm>
#include <optional>
#include <queue>

namespace relay {

namespace {

constexpr int kDeltaRow[4] = {-1, 0, 1, 0}; // up, right, down, left
constexpr int kDeltaCol[4] = {0, 1, 0, -1};

// BFS distance (in moves) from start to every floor tile; -1 = unreachable.
std::vector<std::vector<int>> bfsDistances(const Terrain& terrain, Cell start) {
    std::vector<std::vector<int>> dist(
        rowCount(terrain), std::vector<int>(colCount(terrain), -1));
    std::queue<Cell> frontier;
    dist[start.row][start.col] = 0;
    frontier.push(start);
    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (int d = 0; d < 4; ++d) {
            const Cell next{current.row + kDeltaRow[d], current.col + kDeltaCol[d]};
            if (!isFloor(terrain, next) || dist[next.row][next.col] != -1) continue;
            dist[next.row][next.col] = dist[current.row][current.col] + 1;
            frontier.push(next);
        }
    }
    return dist;
}

// Farthest floor tile from start; ties go to the smallest row, then column.
Cell farthestTile(const Terrain& terrain, Cell start) {
    const auto dist = bfsDistances(terrain, start);
    Cell best = start;
    int bestDist = 0;
    for (int r = 0; r < rowCount(terrain); ++r) { // row-major scan = tie-break order
        for (int c = 0; c < colCount(terrain); ++c) {
            if (dist[r][c] > bestDist) {
                bestDist = dist[r][c];
                best = Cell{r, c};
            }
        }
    }
    return best;
}

std::vector<Plans::Command> asMoves(const std::vector<Cell>& route) {
    return std::vector<Plans::Command>(route.begin(), route.end());
}

enum class AttemptOutcome { Accepted, RouteTooShort, CoreReachable, NoPlacement, ReplayRejected };

// One full attempt: maze -> objectives -> support placement -> replay check.
AttemptOutcome tryAttempt(std::mt19937& rng, const GenerationOptions& options,
                          GeneratedLevel& out) {
    const MazeResult maze = carveMaze(rng);
    out.maze = maze;
    if (!maze.valid) return AttemptOutcome::NoPlacement;

    // Runner starts in a random carved room (odd row and column).
    const int room = static_cast<int>(rng() % 9);
    const Cell runner{1 + 2 * (room / 3), 1 + 2 * (room % 3)};

    // Farthest floor tile = dead end for the cart; the tile before it is the exit.
    const Cell far = farthestTile(maze.terrain, runner);
    auto toFar = findPath(maze.terrain, runner, far);
    if (!toFar) return AttemptOutcome::NoPlacement;
    std::vector<Cell> route{runner};                   // index 0 = Runner start
    route.insert(route.end(), toFar->begin(), toFar->end());
    const Cell parking = route.back();
    route.pop_back();                                  // parking tile leaves the route

    const int moves = static_cast<int>(route.size()) - 1; // L
    if (moves < 4) return AttemptOutcome::RouteTooShort;

    const Cell exit = route.back();
    const Cell gate = route[moves / 2];                // index floor(L/2)
    const Cell core = route[moves / 2 + 1];            // next index

    // BFS again with the gate blocked: the core must be unreachable.
    const std::vector<Cell> reachable = reachableCells(maze.terrain, runner, gate);
    for (const Cell& c : reachable) {
        if (c == core) return AttemptOutcome::CoreReachable;
    }

    // Reachable tiles off the Runner's route go to the placement helper,
    // which returns candidate placements in a fixed order.
    const std::vector<SupportPlacement> placements = supportPlacements(reachable, route);
    if (placements.empty()) return AttemptOutcome::NoPlacement;

    bool anyRouted = false;
    for (const SupportPlacement& p : placements) {
        const auto toPlate = findPath(maze.terrain, p.engineer, p.plate, gate);
        const auto toSwitch = findPath(maze.terrain, p.scout, p.switchTile, gate);
        if (!toPlate || !toSwitch) continue;           // both must work with the gate closed
        anyRouted = true;

        Level level;
        level.terrain = maze.terrain;
        level.engineer = p.engineer;
        level.scout = p.scout;
        level.runner = runner;
        level.plate = p.plate;
        level.gate = gate;
        level.switchTile = p.switchTile;
        level.core = core;
        level.exit = exit;
        level.cartParking = parking;

        Plans direct;
        direct.engineer = asMoves(*toPlate); // empty queue afterwards: Engineer holds the plate
        direct.scout = asMoves(*toSwitch);
        direct.runner = asMoves(std::vector<Cell>(route.begin() + 1, route.end()));

        // Separate Simulation instance for the trials; the player's board is untouched.
        std::optional<Simulation> trial;
        ReplayHooks hooks;
        hooks.start = [&](const Level& lv, const Plans& plans) {
            trial.emplace(lv);
            trial->start(plans);
        };
        hooks.step = [&]() {
            if (options.forceReject) return ReplayResult::Failed;
            return trial->stepTick();
        };

        ++out.placementsTried;
        const auto win = validateReplay(level, direct, hooks);
        if (!win) continue;

        out.level = level;
        out.winningPlan = win->plans;
        out.deliveryTick = win->deliveryTick;
        return AttemptOutcome::Accepted;
    }
    return anyRouted ? AttemptOutcome::ReplayRejected : AttemptOutcome::NoPlacement;
}

} // namespace

GeneratedLevel generateLevel(unsigned seed, const GenerationOptions& options) {
    GeneratedLevel out;
    out.seed = seed;
    out.level = trainingLevel();

    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed)); // one generator, reused
    for (int attempt = 1; attempt <= options.maxAttempts; ++attempt) {
        out.attempt = attempt;
        switch (tryAttempt(rng, options, out)) {
            case AttemptOutcome::Accepted:
                out.ok = true;
                out.message = "Generated map: seed " + std::to_string(seed) +
                              ", accepted attempt " + std::to_string(attempt) +
                              ", replay delivers on tick " + std::to_string(out.deliveryTick);
                return out;
            case AttemptOutcome::RouteTooShort: ++out.rejected.routeTooShort; break;
            case AttemptOutcome::CoreReachable: ++out.rejected.coreReachable; break;
            case AttemptOutcome::NoPlacement: ++out.rejected.noPlacement; break;
            case AttemptOutcome::ReplayRejected: ++out.rejected.replayRejected; break;
        }
    }
    out.ok = false;
    out.level = trainingLevel(); // keep the fixed map usable
    out.winningPlan = Plans{};
    out.deliveryTick = 0;
    out.message = "Map generation failed after " + std::to_string(out.attempt) +
                  " attempts (seed " + std::to_string(seed) +
                  "). The fixed map can still be played.";
    return out;
}

bool sameLevel(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout &&
           a.runner == b.runner && a.plate == b.plate && a.gate == b.gate &&
           a.switchTile == b.switchTile && a.core == b.core && a.exit == b.exit &&
           a.cartParking == b.cartParking;
}

} // namespace relay
