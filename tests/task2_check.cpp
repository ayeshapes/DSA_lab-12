// Task 2 console checks: editable plans and FIFO command execution.
#include "check.hpp"

using namespace relay;

int main() {
    const Level level = trainingLevel();
    const Cell B3 = *parseCell("B3"), C2 = *parseCell("C2"), E3 = *parseCell("E3");
    const Cell C3 = *parseCell("C3");
    const Plans::Command moveToC3 = C3;

    // ---- Editable plans ----
    PlanEditor editor(level);
    CHECK(editor.plannedEnd(Robot::Runner) == level.runner);
    CHECK(editor.appendDestination(Robot::Runner, B3));
    CHECK(editor.appendDestination(Robot::Runner, E3)); // appended from B3
    CHECK(editor.commands(Robot::Runner).size() == 4);
    CHECK(editor.plannedEnd(Robot::Runner) == E3);

    // A Wait leaves the planned position unchanged.
    editor.appendWait(Robot::Runner);
    CHECK(editor.commands(Robot::Runner).size() == 5);
    CHECK(!editor.commands(Robot::Runner).back().has_value());
    CHECK(editor.plannedEnd(Robot::Runner) == E3);

    // The current endpoint adds zero moves and succeeds.
    CHECK(editor.appendDestination(Robot::Runner, E3));
    CHECK(editor.commands(Robot::Runner).size() == 5);

    // A wall destination is rejected and existing commands stay intact.
    CHECK(!editor.appendDestination(Robot::Runner, C2));
    CHECK(!editor.appendDestination(Robot::Runner, Cell{9, 9}));
    CHECK(editor.commands(Robot::Runner).size() == 5);

    // Clearing one robot leaves the others alone.
    CHECK(editor.appendDestination(Robot::Scout, level.switchTile));
    editor.clear(Robot::Runner);
    CHECK(editor.commands(Robot::Runner).empty());
    CHECK(editor.commands(Robot::Scout).size() == 1);
    CHECK(editor.plannedEnd(Robot::Runner) == level.runner);

    // ---- Queues start as copies of the lists ----
    Simulation sim(level);
    Plans plans = trainingPlan();
    sim.start(plans);
    CHECK(sim.queue(Robot::Engineer).size() == 4);
    CHECK(sim.queue(Robot::Scout).size() == 1);
    CHECK(sim.queue(Robot::Runner).size() == 4);
    plans.runner.clear(); // editing the lists later must not touch the queues
    CHECK(sim.queue(Robot::Runner).size() == 4);

    // ---- Move legal: moves, pops ----
    auto a = sim.executeFront(Robot::Runner);
    CHECK(a.kind == ActionKind::Move && sim.position(Robot::Runner) == B3);
    CHECK(sim.queue(Robot::Runner).size() == 3);

    // ---- Move blocked: stays, reason recorded, Move retained for retry ----
    CHECK(!sim.gateOpen());
    a = sim.executeFront(Robot::Runner); // C3 is the closed gate
    CHECK(a.kind == ActionKind::Blocked && a.reason == "closed gate");
    CHECK(sim.position(Robot::Runner) == B3);
    CHECK(sim.queue(Robot::Runner).size() == 3);
    CHECK(sim.queue(Robot::Runner).front() == moveToC3);
    a = sim.executeFront(Robot::Runner); // retry, still closed
    CHECK(a.kind == ActionKind::Blocked && sim.queue(Robot::Runner).size() == 3);

    // Engineer reaches the plate: the gate opens at once, the retry succeeds.
    a = sim.executeFront(Robot::Engineer);
    CHECK(a.kind == ActionKind::Move && sim.gateOpen());
    a = sim.executeFront(Robot::Runner);
    CHECK(a.kind == ActionKind::Move && sim.position(Robot::Runner) == C3);

    // ---- Wait: stays one tick and is removed ----
    a = sim.executeFront(Robot::Engineer);
    CHECK(a.kind == ActionKind::Wait && sim.queue(Robot::Engineer).size() == 2);
    CHECK(sim.position(Robot::Engineer) == level.plate);

    // Leaving closes the gate; a robot already inside may still leave.
    sim.executeFront(Robot::Engineer); // Wait
    a = sim.executeFront(Robot::Engineer); // back to A2
    CHECK(a.kind == ActionKind::Move && !sim.gateOpen());
    a = sim.executeFront(Robot::Runner); // D3 from inside the closed gate
    CHECK(a.kind == ActionKind::Move && sim.position(Robot::Runner) == level.core);
    CHECK(sim.runnerHasCore());

    // ---- Empty queue: stays and stays empty ----
    a = sim.executeFront(Robot::Engineer);
    CHECK(a.kind == ActionKind::Idle && sim.queue(Robot::Engineer).empty());

    // ---- Tile effects: switch freezes the cart; exit with core delivers ----
    CHECK(!sim.cartFrozen());
    sim.executeFront(Robot::Scout);
    CHECK(sim.cartFrozen());
    CHECK(!sim.delivered());
    sim.executeFront(Robot::Runner); // E3
    CHECK(sim.delivered());

    // ---- Other blocked reasons ----
    Plans odd;
    odd.engineer = {Cell{0, 0}};        // A1 is a wall
    odd.runner = {Cell{1, 0}};          // A2 holds the Engineer
    odd.scout = {Cell{3, 4}};           // far away: not adjacent
    sim.start(odd);
    CHECK(sim.executeFront(Robot::Engineer).reason == "wall");
    CHECK(sim.executeFront(Robot::Runner).reason == "occupied by Engineer");
    CHECK(sim.executeFront(Robot::Scout).reason == "not adjacent");

    // Restarting rebuilds the queues from scratch.
    sim.start(trainingPlan());
    CHECK(sim.position(Robot::Runner) == level.runner && sim.queue(Robot::Runner).size() == 4);

    return finishChecks("task2_check");
}
