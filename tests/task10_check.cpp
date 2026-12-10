// Task 10 evidence: console vs window logic, pause/step, seed repeat, edge planning,
// and the scripted playtest scenario (broken Engineer plan -> fail -> reset -> repair).
// The window calls the same Game functions, so these runs are what raylib shows.
// Usage: task10_check [seed]
#include "check.hpp"
#include "game.hpp"

#include <cstdlib>
#include <sstream>

using namespace relay;

namespace {

Cell at(const char* name) { return *parseCell(name); }
void click(Game& g, const char* name) { g.clickCell(at(name)); }

void heading(const std::string& title) {
    std::cout << "\n==================== " << title << " ====================\n";
}

std::string queueFronts(const Simulation& sim) {
    std::ostringstream out;
    for (int i = 0; i < robotCount; ++i) {
        const CommandQueue& q = sim.queue(static_cast<Robot>(i));
        out << (i ? " " : "") << robotName(static_cast<Robot>(i))[0] << "="
            << (q.empty() ? "-" : (q.front() ? cellName(*q.front()) : "Wait"));
    }
    return out.str();
}

std::string positions(const Simulation& sim) {
    std::ostringstream out;
    out << "E " << cellName(sim.position(Robot::Engineer)) << "  S " << cellName(sim.position(Robot::Scout))
        << "  R " << cellName(sim.position(Robot::Runner)) << "  cart " << cellName(sim.cart())
        << (sim.cartFrozen() ? " (frozen)" : "") << "  gate " << (sim.gateOpen() ? "open" : "closed")
        << "  core " << (sim.runnerHasCore() ? "carried" : "on floor");
    return out.str();
}

void frames(Game& g, double seconds) {
    const int n = static_cast<int>(seconds * 60 + 0.5);
    for (int i = 0; i < n; ++i) g.update(1.0 / 60.0);
}

std::vector<std::string> eventTexts(const Game& g) {
    std::vector<std::string> out;
    for (const GameEvent& e : g.events()) out.push_back(e.text);
    return out;
}

} // namespace

int main(int argc, char** argv) {
    unsigned long seed = 12345;
    if (argc > 1) seed = std::strtoul(argv[1], nullptr, 10);

    // ---------------- 1. Compare two runs: console vs window logic ----------------
    heading("Compare two runs: fixed plan, console Simulation vs Game (window path)");
    {
        Simulation console(trainingLevel());
        console.start(trainingPlan());

        Game game; // plan entered with the same clicks a player makes, then stepped like the Step button
        click(game, "A2"); click(game, "B2"); game.addWait(); game.addWait(); click(game, "A2");
        click(game, "A4"); click(game, "B4");
        click(game, "A3"); click(game, "E3");
        CHECK(game.editor().plans().engineer == trainingPlan().engineer);

        bool allSame = true;
        std::cout << "tick | console positions / queue fronts | window matches\n";
        while (console.result() == ReplayResult::Running) {
            console.stepTick();
            game.step();
            const bool same = positions(console) == positions(game.sim()) &&
                              queueFronts(console) == queueFronts(game.sim()) &&
                              console.tick() == game.tick() && console.result() == game.sim().result();
            allSame = allSame && same;
            std::cout << "  " << console.tick() << "  | " << positions(console) << " | " << queueFronts(console)
                      << " | " << (same ? "match" : "MISMATCH") << '\n';
        }
        std::cout << "Outcome: console " << resultName(console.result()) << " at tick " << console.tick()
                  << ", window " << resultName(game.sim().result()) << " at tick " << game.tick() << '\n';
        CHECK(allSame);
        CHECK(console.result() == ReplayResult::Delivered && console.tick() == 4);
        CHECK(game.mode() == Mode::Finished);
    }

    // ---------------- 2. Pause and step ----------------
    heading("Pause and step");
    {
        Game g;
        click(g, "A2"); click(g, "B2"); g.addWait(); g.addWait(); click(g, "A2");
        click(g, "A4"); click(g, "B4"); click(g, "A3"); click(g, "E3");
        g.run();
        frames(g, 1.05);
        g.pause();
        const int frozen = g.tick();
        frames(g, 5.0);
        std::cout << "Paused at tick " << frozen << "; after 5 s paused: tick " << g.tick() << '\n';
        CHECK(g.tick() == frozen);
        g.step();
        std::cout << "After one Step: tick " << g.tick() << '\n';
        CHECK(g.tick() == frozen + 1);
    }

    // ---------------- 3. Repeat a seed: winning replay, reset, same plan ----------------
    heading("Repeat a seed");
    {
        Game g;
        CHECK(g.generate(static_cast<unsigned>(seed)));
        std::cout << "Seed " << g.seed() << ", accepted attempt " << g.acceptedAttempt() << '\n';
        const Level first = g.level();
        CHECK(g.loadReplayPlan());
        g.run();
        frames(g, 8.0);
        const int tick1 = g.tick();
        const auto events1 = eventTexts(g);
        const ReplayResult result1 = g.sim().result();
        std::cout << "Run 1: " << resultName(result1) << " at tick " << tick1 << '\n';
        for (const auto& e : events1) std::cout << "   " << e << '\n';
        CHECK(result1 == ReplayResult::Delivered);

        g.reset();
        g.run(); // same plan, no re-planning
        frames(g, 8.0);
        std::cout << "Run 2 (after Reset): " << resultName(g.sim().result()) << " at tick " << g.tick() << '\n';
        CHECK(g.tick() == tick1 && g.sim().result() == result1);
        CHECK(eventTexts(g) == events1);

        Game other;
        CHECK(other.generate(static_cast<unsigned>(seed)));
        CHECK(sameLevel(first, other.level()));
        std::cout << "Generating seed " << seed << " again: identical layout\n";
    }

    // ---------------- 4. Change map size: plan near the board edge ----------------
    heading("Change map size: edge planning on a generated 7 x 7 board");
    {
        Game g;
        CHECK(g.generate(static_cast<unsigned>(seed)));
        const float ox = 60, oy = 95, tile = 80; // layout used by the window for 7 x 7
        int checked = 0;
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                const Cell cell{r, c};
                if (!(r == 0 || c == 0 || r == 6 || c == 6)) continue;
                const float px = ox + (c + 0.5f) * tile;
                const float py = oy + (r + 0.5f) * tile;
                const auto hit = pixelToCell(px, py, ox, oy, tile, 7, 7);
                CHECK(hit && *hit == cell);
                ++checked;
            }
        }
        std::cout << "Border pixels checked: " << checked << " (all map to the clicked tile)\n";
        g.clickCell(g.level().runner);
        Cell farFloor = g.level().runner; // bottom-right-most floor tile other than the start
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 7; ++c)
                if (isFloor(g.level().terrain, {r, c}) && !(Cell{r, c} == g.level().runner) &&
                    (r + c >= farFloor.row + farFloor.col)) farFloor = {r, c};
        g.clickCell(farFloor);
        CHECK(g.editor().plannedEnd(Robot::Runner) == farFloor);
        std::cout << "Runner planned from " << cellName(g.level().runner) << " to " << cellName(farFloor) << ": "
                  << g.editor().commands(Robot::Runner).size() << " moves\n";
    }

    // ---------------- 5. Scripted playtest: broken Engineer plan ----------------
    heading("Playtest script: broken Engineer plan -> failed move -> reset -> edit -> win");
    {
        Game g;
        click(g, "A2"); click(g, "B2"); click(g, "A2");           // Engineer without waits
        click(g, "A4"); click(g, "B4");
        click(g, "A3"); click(g, "E3");
        g.run();
        frames(g, 7.0);
        for (const auto& e : eventTexts(g)) std::cout << "   " << e << '\n';
        std::cout << "Result: " << resultName(g.sim().result()) << " at tick " << g.tick() << '\n';
        CHECK(g.sim().result() == ReplayResult::Failed && g.tick() == tickLimit);
        g.reset();
        click(g, "A2");
        g.clearPlan();
        click(g, "B2"); g.addWait(); click(g, "A2");
        g.run();
        frames(g, 3.0);
        for (const auto& e : eventTexts(g)) std::cout << "   " << e << '\n';
        std::cout << "After repair: " << resultName(g.sim().result()) << " at tick " << g.tick() << '\n';
        CHECK(g.sim().result() == ReplayResult::Delivered && g.tick() == 4);
    }

    return finishChecks("task10_check");
}
