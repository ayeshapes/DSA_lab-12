// Task 6 console checks: objective placement and winning-replay validation.
// Usage: task6_check [seed]   (prompts for the seed when none is given)
#include "check.hpp"
#include "generator.hpp"

#include <cstdlib>
#include <set>

using namespace relay;

static void printBoard(const Level& lv) {
    std::vector<std::string> grid = lv.terrain;
    auto put = [&](Cell c, char ch) { grid[c.row][c.col] = ch; };
    put(lv.plate, 'P');
    put(lv.switchTile, 'w');
    put(lv.cartParking, 'C');
    put(lv.core, 'o');
    put(lv.gate, 'G');
    put(lv.exit, 'X');
    put(lv.engineer, 'E');
    put(lv.scout, 'S');
    put(lv.runner, 'R');
    for (const std::string& row : grid) {
        std::cout << "  ";
        for (char ch : row) std::cout << ch << ' ';
        std::cout << '\n';
    }
    std::cout << "  E/S/R robots  C cart parking  P plate  w switch  G gate  o core  X exit\n";
}

static std::string planText(const std::vector<Plans::Command>& list) {
    std::string text;
    for (const auto& c : list) {
        if (!text.empty()) text += ' ';
        text += c ? cellName(*c) : "Wait";
    }
    return text.empty() ? "(empty)" : text;
}

// Re-run a winning plan on a brand new Simulation; returns the delivery tick or 0.
static int replayTick(const Level& level, const Plans& plan) {
    Simulation sim(level);
    sim.start(plan);
    for (int t = 1; t <= tickLimit; ++t) {
        if (sim.stepTick() == ReplayResult::Delivered) return t;
    }
    return 0;
}

// Everything the manual requires of an accepted board.
static void checkBoard(const GeneratedLevel& g) {
    const Level& lv = g.level;
    CHECK(g.ok);
    CHECK(rowCount(lv.terrain) == 7 && colCount(lv.terrain) == 7);

    // Runner -> exit route keeps the placement rules: L >= 4, gate at floor(L/2), core next.
    const auto route = findPath(lv, lv.runner, lv.exit);
    CHECK(route.has_value());
    if (!route) return;
    const int L = static_cast<int>(route->size());
    CHECK(L >= 4);
    CHECK((*route)[L / 2 - 1] == lv.gate);     // route omits the start, so index i -> [i - 1]
    CHECK((*route)[L / 2] == lv.core);
    CHECK(route->back() == lv.exit);

    // Parking is the dead end next to the exit.
    const auto toParking = findPath(lv, lv.runner, lv.cartParking);
    CHECK(toParking.has_value());
    if (toParking) {
        CHECK(static_cast<int>(toParking->size()) == L + 1);
        CHECK((*toParking)[L - 1] == lv.exit);
    }

    // Closing the gate cuts the Runner off from the core.
    bool coreSeen = false;
    for (const Cell& c : reachableCells(lv.terrain, lv.runner, lv.gate)) {
        if (c == lv.core) coreSeen = true;
    }
    CHECK(!coreSeen);

    // Four distinct support positions, off the route, both able to work with the gate closed.
    const std::set<std::pair<int, int>> distinct = {
        {lv.engineer.row, lv.engineer.col}, {lv.plate.row, lv.plate.col},
        {lv.scout.row, lv.scout.col}, {lv.switchTile.row, lv.switchTile.col}};
    CHECK(distinct.size() == 4);
    for (const Cell& c : {lv.engineer, lv.plate, lv.scout, lv.switchTile}) {
        CHECK(!(c == lv.runner) && !(c == lv.gate) && !(c == lv.core) &&
              !(c == lv.exit) && !(c == lv.cartParking));
        for (const Cell& r : *route) CHECK(!(c == r));
    }
    CHECK(findPath(lv.terrain, lv.engineer, lv.plate, lv.gate).has_value());
    CHECK(findPath(lv.terrain, lv.scout, lv.switchTile, lv.gate).has_value());

    // The stored replay wins from the original state, on a fresh simulation, by tick 12.
    const int tick = replayTick(lv, g.winningPlan);
    CHECK(tick >= 1 && tick <= tickLimit);
    CHECK(tick == g.deliveryTick);
}

int main(int argc, char** argv) {
    unsigned long seed = 12345;
    if (argc > 1) {
        seed = std::strtoul(argv[1], nullptr, 10);
    } else {
        std::cout << "Enter seed: ";
        std::string line;
        if (std::getline(std::cin, line) && !line.empty()) {
            seed = std::strtoul(line.c_str(), nullptr, 10);
        }
    }

    // --- Accepted board for the user's seed ---
    const GeneratedLevel g = generateLevel(static_cast<unsigned>(seed));
    std::cout << "Seed " << g.seed << '\n';
    std::cout << "Accepted attempt number: " << g.attempt << '\n';
    std::cout << g.message << '\n';
    std::cout << "Maze: rooms visited " << g.maze.roomsVisited << ", passages "
              << g.maze.passagesCarved << ", reachable floor " << g.maze.reachableFloor << '\n';
    std::cout << "Support placements replayed: " << g.placementsTried
              << " | rejected attempts: route too short " << g.rejected.routeTooShort
              << ", core reachable " << g.rejected.coreReachable
              << ", no placement " << g.rejected.noPlacement
              << ", replay rejected " << g.rejected.replayRejected << '\n';
    if (g.ok) {
        printBoard(g.level);
        std::cout << "Runner " << cellName(g.level.runner) << "  gate " << cellName(g.level.gate)
                  << "  core " << cellName(g.level.core) << "  exit " << cellName(g.level.exit)
                  << "  cart parking " << cellName(g.level.cartParking) << '\n';
        std::cout << "Engineer " << cellName(g.level.engineer) << " -> plate "
                  << cellName(g.level.plate) << ", Scout " << cellName(g.level.scout)
                  << " -> switch " << cellName(g.level.switchTile) << '\n';
        std::cout << "Winning replay (delivers on tick " << g.deliveryTick << "):\n"
                  << "  Engineer: " << planText(g.winningPlan.engineer) << '\n'
                  << "  Scout:    " << planText(g.winningPlan.scout) << '\n'
                  << "  Runner:   " << planText(g.winningPlan.runner) << '\n';
    }
    checkBoard(g);

    // --- Same seed twice: identical layouts in the same build ---
    const GeneratedLevel again = generateLevel(static_cast<unsigned>(seed));
    CHECK(sameLevel(g.level, again.level));
    CHECK(g.attempt == again.attempt && g.deliveryTick == again.deliveryTick);
    CHECK(g.winningPlan.engineer == again.winningPlan.engineer);
    CHECK(g.winningPlan.scout == again.winningPlan.scout);
    CHECK(g.winningPlan.runner == again.winningPlan.runner);
    std::cout << "Same seed twice: identical layout, plan and attempt number\n";

    // --- Forced rejection: all 100 attempts fail, fixed map stays playable ---
    GenerationOptions force;
    force.forceReject = true;
    const GeneratedLevel failed = generateLevel(static_cast<unsigned>(seed), force);
    std::cout << "Forced rejection: " << failed.message << '\n';
    CHECK(!failed.ok);
    CHECK(failed.attempt == maxGenerationAttempts);
    CHECK(sameLevel(failed.level, trainingLevel()));
    {
        Simulation sim(failed.level); // the fixed map still runs after a failed generation
        sim.start(trainingPlan());
        ReplayResult r = ReplayResult::Running;
        for (int t = 0; t < tickLimit && r == ReplayResult::Running; ++t) r = sim.stepTick();
        CHECK(r == ReplayResult::Delivered);
    }

    // --- Many seeds: every accepted board satisfies the manual's rules ---
    int accepted = 0, maxAttempt = 0, failedSeeds = 0;
    long attemptSum = 0;
    for (unsigned s = 1; s <= 500; ++s) {
        const GeneratedLevel gl = generateLevel(s);
        if (!gl.ok) { ++failedSeeds; continue; }
        ++accepted;
        attemptSum += gl.attempt;
        maxAttempt = std::max(maxAttempt, gl.attempt);
        const int before = g_failures;
        checkBoard(gl);
        if (g_failures != before) std::cerr << "  (seed " << s << " broke a rule)\n";
    }
    CHECK(accepted > 0);
    CHECK(maxAttempt <= maxGenerationAttempts);
    std::cout << "Seeds 1..500: accepted " << accepted << ", no board " << failedSeeds
              << ", mean accepted attempt "
              << (accepted ? static_cast<double>(attemptSum) / accepted : 0.0)
              << ", worst " << maxAttempt << '\n';

    return finishChecks("task6_check");
}
