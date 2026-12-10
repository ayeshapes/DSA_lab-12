// Task 9 console checks: Run / Pause / Step / Reset, timing, blocked-move
// explanation and the rules around editing. Same Game calls the window uses.
#include "check.hpp"
#include "game.hpp"

using namespace relay;

namespace {

Cell at(const char* name) { return *parseCell(name); }
void click(Game& g, const char* name) { g.clickCell(at(name)); }

void planTraining(Game& g, int engineerWaits) {
    click(g, "A2");
    click(g, "B2");
    for (int i = 0; i < engineerWaits; ++i) g.addWait();
    click(g, "A2");
    click(g, "A4");
    click(g, "B4");
    click(g, "A3");
    click(g, "E3");
}

// Feed 60 FPS frames for `seconds`.
void frames(Game& g, double seconds) {
    const int n = static_cast<int>(seconds * 60 + 0.5);
    for (int i = 0; i < n; ++i) g.update(1.0 / 60.0);
}

bool hasEvent(const Game& g, const std::string& text) {
    for (const GameEvent& e : g.events()) {
        if (e.text == text) return true;
    }
    return false;
}

} // namespace

int main() {
    // ---------- timing: about two ticks per second ----------
    {
        Game g;
        planTraining(g, 2);
        g.run();
        CHECK(g.mode() == Mode::Running);
        frames(g, 0.45);
        CHECK(g.tick() == 0);        // 0.5 s not reached yet
        frames(g, 0.10);
        CHECK(g.tick() == 1);
        frames(g, 1.5);              // about 2.05 s of running time in total
        CHECK(g.tick() == 4);
        CHECK(g.mode() == Mode::Finished); // delivered on tick 4, nothing advances any more
        CHECK(g.sim().result() == ReplayResult::Delivered);
        frames(g, 3.0);
        CHECK(g.tick() == 4);
    }

    // ---------- pause for five seconds, then Step once ----------
    {
        Game g;
        planTraining(g, 2);
        g.run();
        frames(g, 0.55);
        CHECK(g.tick() == 1);
        g.pause();
        CHECK(g.mode() == Mode::Paused);
        frames(g, 5.0);
        CHECK(g.tick() == 1);        // clock frozen
        g.step();
        CHECK(g.tick() == 2);        // exactly one tick
        CHECK(g.mode() == Mode::Paused);
        frames(g, 5.0);
        CHECK(g.tick() == 2);
        g.run();                     // resume with the current queues
        frames(g, 1.2);
        CHECK(g.mode() == Mode::Finished && g.sim().result() == ReplayResult::Delivered);
    }

    // ---------- Step straight from planning ----------
    {
        Game g;
        planTraining(g, 2);
        g.step();
        CHECK(g.tick() == 1 && g.mode() == Mode::Paused);
        g.step(); g.step();
        CHECK(g.tick() == 3 && g.mode() == Mode::Paused);
        g.step();                    // delivery tick: the run ends
        CHECK(g.tick() == 4 && g.mode() == Mode::Finished);
        g.step();                    // no effect after the mission ends
        CHECK(g.tick() == 4);
    }

    // ---------- broken plan: blocked move is explained, then reset and repair ----------
    {
        Game g;
        planTraining(g, 0);          // Engineer B2, A2 (no waits)
        g.step();                    // tick 1
        CHECK(g.blockedLastTick().empty());
        g.step();                    // tick 2: Runner at B3 cannot enter the closed gate
        const auto blocked = g.blockedLastTick();
        CHECK(blocked.size() == 1);
        if (!blocked.empty()) {
            CHECK(blocked[0].robot == Robot::Runner);
            CHECK(blocked[0].target == at("C3"));
            CHECK(blocked[0].reason == "closed gate");
        }
        CHECK(g.nextCommand(Robot::Runner) == "C3");   // Move retained at the queue front
        CHECK(hasEvent(g, "Tick 2 | Runner at B3 | C3 blocked by closed gate | Move retained"));
        for (const GameEvent& e : g.events()) {
            if (e.text.find("blocked") != std::string::npos) std::cout << "Example event: " << e.text << '\n';
        }

        g.run();
        frames(g, 6.0);
        CHECK(g.mode() == Mode::Finished && g.sim().result() == ReplayResult::Failed);
        CHECK(g.tick() == tickLimit);                  // timeout at tick 12
        CHECK(hasEvent(g, "Tick 12 | Deadline reached, core not delivered"));

        // Editing is locked until Reset, and Reset keeps the plans.
        const Plans before = g.editor().plans();
        click(g, "A2");
        CHECK(g.editor().plans().engineer == before.engineer);
        g.reset();
        CHECK(g.mode() == Mode::Planning && g.tick() == 0);
        CHECK(g.events().empty() && g.blockedLastTick().empty());
        CHECK(g.editor().plans().engineer == before.engineer);
        CHECK(g.editor().plans().runner == before.runner);
        CHECK(g.sim().position(Robot::Runner) == at("A3"));

        // Repair: select the Engineer, clear, and plan B2, Wait, A2 (one wait is enough).
        click(g, "A2");
        CHECK(g.selected() && *g.selected() == Robot::Engineer);
        CHECK(g.clearPlan());
        click(g, "B2");
        CHECK(g.addWait());
        click(g, "A2");
        g.run();
        frames(g, 2.5);
        CHECK(g.mode() == Mode::Finished && g.sim().result() == ReplayResult::Delivered);
        CHECK(g.tick() == 4);
    }

    // ---------- editing is locked while running or paused ----------
    {
        Game g;
        planTraining(g, 2);
        g.run();
        const Plans before = g.editor().plans();
        click(g, "A2");
        CHECK(!g.addWait());
        CHECK(!g.clearPlan());
        CHECK(g.editor().plans().engineer == before.engineer);
        g.pause();
        CHECK(!g.addWait());
        g.reset();
        CHECK(g.canEdit());
        click(g, "A2");
        CHECK(g.addWait());
    }

    // ---------- Reset mid-run restores the initial state ----------
    {
        Game g;
        planTraining(g, 2);
        g.run();
        frames(g, 1.05);
        CHECK(g.tick() == 2);
        g.reset();
        CHECK(g.tick() == 0 && g.mode() == Mode::Planning && g.clock() == 0.0);
        CHECK(g.sim().position(Robot::Engineer) == at("A2"));
        CHECK(!g.sim().gateOpen() && !g.sim().cartFrozen() && !g.sim().runnerHasCore());
        frames(g, 5.0);              // not running: nothing happens
        CHECK(g.tick() == 0);
    }

    // ---------- switching levels clears plans and the old run ----------
    {
        Game g;
        planTraining(g, 2);
        g.run();
        frames(g, 0.6);
        CHECK(g.generate(777));
        CHECK(g.mode() == Mode::Planning && g.tick() == 0);
        for (int i = 0; i < robotCount; ++i) CHECK(g.editor().commands(static_cast<Robot>(i)).empty());
        CHECK(g.events().empty());
    }

    return finishChecks("task9_check");
}
