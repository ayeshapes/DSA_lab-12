// Task 4: trace the successful plan, the broken plan, the minimal repair,
// and the additional checks. Prints every tick and exits non-zero on mismatch.
#include "check.hpp"

#include <sstream>

using namespace relay;

namespace {

struct RunSummary {
    ReplayResult result;
    int tick;
    std::string text;
};

RunSummary runTrace(Simulation& sim, const Plans& plans) {
    sim.start(plans);
    std::ostringstream out;
    out << "tick 0\n" << renderBoard(sim);
    while (sim.result() == ReplayResult::Running) {
        sim.stepTick();
        out << formatTick(sim.history().back()) << renderBoard(sim);
    }
    out << "=> " << resultName(sim.result()) << " at tick " << sim.tick() << "\n";
    return {sim.result(), sim.tick(), out.str()};
}

Plans withEngineerWaits(int waits) {
    Plans p = trainingPlan();
    // Engineer: B2 -> [waits] -> A2
    p.engineer = {*parseCell("B2")};
    for (int i = 0; i < waits; ++i) p.engineer.push_back(std::nullopt);
    p.engineer.push_back(*parseCell("A2"));
    return p;
}

void heading(const std::string& title) {
    std::cout << "\n==================== " << title << " ====================\n";
}

} // namespace

int main() {
    const Level level = trainingLevel();
    Simulation sim(level);

    // ---- 1. Successful plan ----
    heading("Successful plan: Engineer B2,Wait,Wait,A2 | Scout B4 | Runner B3,C3,D3,E3");
    const RunSummary good = runTrace(sim, trainingPlan());
    std::cout << good.text;
    CHECK(good.result == ReplayResult::Delivered && good.tick == 4);
    CHECK(sim.history()[0].gateOpen && sim.history()[0].cartFrozen);
    CHECK(sim.history()[1].positions[2] == *parseCell("C3"));
    CHECK(sim.history()[2].positions[2] == *parseCell("D3") && sim.history()[2].hasCore);
    CHECK(sim.history()[3].positions[0] == *parseCell("A2"));

    // ---- 2. Broken plan: both Engineer waits removed ----
    heading("Broken plan: Engineer B2,A2 (no waits)");
    const RunSummary bad = runTrace(sim, withEngineerWaits(0));
    std::cout << bad.text;
    CHECK(bad.result == ReplayResult::Failed && bad.tick == 12);
    // First blocked tick is 2: the Engineer leaves the plate before the Runner
    // acts, so the gate is closed when the Runner tries C3.
    int firstBlocked = 0;
    for (const TickLog& t : sim.history()) {
        if (t.actions[2].kind == ActionKind::Blocked) { firstBlocked = t.tick; break; }
    }
    CHECK(firstBlocked == 2);
    CHECK(sim.history()[1].actions[2].reason == "closed gate");
    CHECK(sim.history()[1].nextCommand[2] == "C3"); // C3 stays at the front
    CHECK(sim.queue(Robot::Runner).size() == 3);    // C3, D3, E3 never ran

    // ---- 3. Fewest Engineer waits that restore success ----
    heading("Repair: fewest Engineer waits between B2 and A2");
    int minWaits = -1;
    for (int waits = 0; waits <= 6; ++waits) {
        Simulation probe(level);
        probe.start(withEngineerWaits(waits));
        while (probe.result() == ReplayResult::Running) probe.stepTick();
        std::cout << waits << " wait(s): " << resultName(probe.result()) << " at tick "
                  << probe.tick() << '\n';
        if (probe.result() == ReplayResult::Delivered) { minWaits = waits; break; }
    }
    CHECK(minWaits == 1);
    std::cout << "Minimum waits = " << minWaits << "\n";
    const RunSummary repaired = runTrace(sim, withEngineerWaits(minWaits));
    std::cout << repaired.text;
    CHECK(repaired.result == ReplayResult::Delivered && repaired.tick == 4);

    // ---- 4. Additional checks, each from the original successful plan ----
    heading("Check: clear the Scout plan");
    {
        Plans p = trainingPlan();
        p.scout.clear();
        const RunSummary r = runTrace(sim, p);
        std::cout << r.text;
        CHECK(sim.history()[3].actions[2].kind == ActionKind::Blocked); // tick 4
        CHECK(sim.history()[3].actions[2].reason == "occupied by cart");
        CHECK(r.result == ReplayResult::Delivered && r.tick == 5);
    }

    heading("Check: delay the Scout by one tick");
    {
        Plans p = trainingPlan();
        p.scout.insert(p.scout.begin(), std::nullopt);
        const RunSummary r = runTrace(sim, p);
        std::cout << r.text;
        CHECK(sim.cartFrozen() && sim.cart() == level.exit); // frozen on E3
        CHECK(r.result == ReplayResult::Failed && r.tick == 12);
    }

    heading("Check: append waypoint C2 (a wall)");
    {
        PlanEditor editor(level, trainingPlan());
        const Plans before = editor.plans();
        const bool accepted = editor.appendDestination(Robot::Runner, *parseCell("C2"));
        std::cout << "append C2 -> " << (accepted ? "accepted" : "rejected") << '\n';
        CHECK(!accepted);
        CHECK(editor.plans().engineer == before.engineer);
        CHECK(editor.plans().scout == before.scout);
        CHECK(editor.plans().runner == before.runner);
        std::cout << "Runner plan still has " << editor.commands(Robot::Runner).size()
                  << " commands\n";
    }

    heading("Check: reset and repeat");
    {
        const RunSummary a = runTrace(sim, trainingPlan());
        sim.reset();
        const RunSummary b = runTrace(sim, trainingPlan());
        CHECK(a.text == b.text);
        CHECK(a.result == b.result && a.tick == b.tick);
        std::cout << "Run 1 and run 2 traces identical: " << (a.text == b.text ? "yes" : "NO")
                  << " (" << resultName(b.result) << " at tick " << b.tick << ")\n";
    }

    return finishChecks("task4_traces");
}
