// Task 3 console checks: one simulation tick, timeout, reset.
#include "check.hpp"

#include <sstream>

using namespace relay;

static std::string runToEnd(Simulation& sim, const Plans& plans) {
    sim.start(plans);
    std::ostringstream trace;
    while (sim.result() == ReplayResult::Running) {
        sim.stepTick();
        trace << formatTick(sim.history().back());
    }
    return trace.str();
}

int main() {
    const Level level = trainingLevel();
    Simulation sim(level);

    // ---- Training plan: delivered on tick 4, matching the manual's table ----
    sim.start(trainingPlan());
    CHECK(sim.tick() == 0 && sim.result() == ReplayResult::Running);

    CHECK(sim.stepTick() == ReplayResult::Running); // tick 1
    {
        const TickLog& t1 = sim.history().back();
        CHECK(t1.tick == 1);
        CHECK(t1.gateOpen);                                  // Engineer on the plate
        CHECK(t1.cartFrozen && t1.cart == level.cartParking); // frozen at E4
        CHECK(!t1.cartMoved);
        CHECK(t1.positions[2] == *parseCell("B3"));          // Runner at B3
    }
    sim.stepTick(); // tick 2
    CHECK(sim.history().back().positions[2] == *parseCell("C3")); // Runner in the gate
    CHECK(sim.history().back().actions[0].kind == ActionKind::Wait);
    sim.stepTick(); // tick 3
    CHECK(sim.history().back().positions[2] == *parseCell("D3"));
    CHECK(sim.history().back().hasCore);
    CHECK(sim.stepTick() == ReplayResult::Delivered); // tick 4
    CHECK(sim.history().back().positions[0] == *parseCell("A2")); // Engineer returned
    CHECK(sim.history().back().positions[2] == *parseCell("E3"));
    CHECK(!sim.history().back().gateOpen);
    CHECK(sim.history().back().cart == level.cartParking);
    CHECK(sim.tick() == 4 && sim.history().size() == 4);

    // Once over, further ticks change nothing.
    CHECK(sim.stepTick() == ReplayResult::Delivered);
    CHECK(sim.tick() == 4 && sim.history().size() == 4);

    // ---- Reset: initial level, tick 0, history cleared; rerun is identical ----
    const std::string first = runToEnd(sim, trainingPlan());
    sim.reset();
    CHECK(sim.tick() == 0 && sim.history().empty());
    CHECK(sim.result() == ReplayResult::Running);
    CHECK(sim.position(Robot::Runner) == level.runner);
    CHECK(sim.cart() == level.cartParking && !sim.cartFrozen() && !sim.runnerHasCore());
    CHECK(sim.queue(Robot::Runner).empty()); // queues are rebuilt when starting again
    const std::string second = runToEnd(sim, trainingPlan());
    CHECK(first == second);

    // ---- Cart alternates parking <-> exit; a Runner win stops before it moves ----
    Plans noScout = trainingPlan();
    noScout.scout.clear();
    sim.start(noScout);
    sim.stepTick();
    CHECK(sim.cart() == level.exit && sim.history().back().cartMoved);        // tick 1
    sim.stepTick();
    CHECK(sim.cart() == level.cartParking);                                    // tick 2
    sim.stepTick();
    CHECK(sim.cart() == level.exit);                                           // tick 3
    sim.stepTick();                                                            // tick 4
    CHECK(sim.history().back().actions[2].kind == ActionKind::Blocked);        // E3 held by cart
    CHECK(sim.history().back().actions[2].reason == "occupied by cart");
    CHECK(sim.cart() == level.cartParking);
    CHECK(sim.stepTick() == ReplayResult::Delivered);                          // tick 5
    CHECK(sim.tick() == 5);
    CHECK(sim.cart() == level.cartParking && !sim.history().back().cartMoved);

    // ---- Deadline: an idle Runner fails after tick 12 ----
    Plans idle;
    sim.start(idle);
    for (int i = 1; i <= 11; ++i) CHECK(sim.stepTick() == ReplayResult::Running);
    CHECK(sim.stepTick() == ReplayResult::Failed);
    CHECK(sim.tick() == 12);
    CHECK(sim.stepTick() == ReplayResult::Failed && sim.tick() == 12);

    // The log prints positions, attempted commands, blocked reasons, gate, core, result.
    sim.start(trainingPlan());
    sim.reset();
    Plans closed;
    closed.runner = {*parseCell("B3"), *parseCell("C3")};
    sim.start(closed);
    sim.stepTick();
    sim.stepTick();
    const std::string line = formatTick(sim.history().back());
    CHECK(line.find("C3 blocked by closed gate") != std::string::npos);
    CHECK(line.find("Gate closed") != std::string::npos);
    CHECK(line.find("Core not collected") != std::string::npos);
    CHECK(line.find("Result Running") != std::string::npos);
    std::cout << line << renderBoard(sim);

    return finishChecks("task3_check");
}
