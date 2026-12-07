// Task 1 console checks: board representation and BFS routing.
#include "check.hpp"

using namespace relay;

int main() {
    const Level level = trainingLevel();
    const Cell A3 = *parseCell("A3");
    const Cell E3 = *parseCell("E3");

    // Names round-trip and A3 is array position [2][0].
    CHECK(A3.row == 2 && A3.col == 0);
    CHECK(cellName(Cell{2, 0}) == "A3");
    CHECK(cellName(Cell{3, 4}) == "E4");
    CHECK(!parseCell("").has_value() && !parseCell("3A").has_value());

    // Dimensions come from the loaded terrain.
    CHECK(rowCount(level.terrain) == 5 && colCount(level.terrain) == 5);
    CHECK(isFloor(level.terrain, level.plate) && isFloor(level.terrain, level.exit));
    CHECK(!isFloor(level.terrain, Cell{0, 0}) && !isFloor(level.terrain, Cell{-1, 2}));

    // Checkpoint: A3 -> E3 is B3, C3, D3, E3 (the gate is walkable in planning,
    // whatever its state at the start of a run).
    auto route = findPath(level, A3, E3);
    CHECK(route.has_value());
    CHECK(route && routeText(*route) == "B3,C3,D3,E3");
    std::cout << "A3 -> E3: " << (route ? routeText(*route) : "none") << '\n';

    // Other training routes used by the lab.
    auto engineer = findPath(level, level.engineer, level.plate);
    CHECK(engineer && routeText(*engineer) == "B2");
    auto scout = findPath(level, level.scout, level.switchTile);
    CHECK(scout && routeText(*scout) == "B4");

    // The start tile is omitted; selecting the current tile adds zero moves.
    auto same = findPath(level, A3, A3);
    CHECK(same.has_value() && same->empty());

    // Wall, out-of-bounds and unreachable targets are rejected.
    CHECK(!findPath(level, A3, *parseCell("C2")).has_value());        // wall
    CHECK(!findPath(level, A3, Cell{-1, 0}).has_value());             // off the top
    CHECK(!findPath(level, A3, Cell{2, 5}).has_value());              // off the right
    CHECK(!findPath(level, A3, Cell{5, 0}).has_value());              // off the bottom
    const Terrain islands = {"#####", "#.#.#", "#####"};
    CHECK(!findPath(islands, Cell{1, 1}, Cell{1, 3}).has_value());    // unreachable

    // Neighbour order is up, right, down, left. In an open 3 x 3 room the
    // route (0,0) -> (2,2) therefore goes B1, C1, C2, C3.
    const Terrain open3 = {"...", "...", "..."};
    auto tie = findPath(open3, Cell{0, 0}, Cell{2, 2});
    CHECK(tie && routeText(*tie) == "B1,C1,C2,C3");

    // Every step of a route is one square up/right/down/left of the previous.
    CHECK(route && route->size() == 4);
    if (route) {
        Cell prev = A3;
        for (Cell step : *route) {
            CHECK(std::abs(prev.row - step.row) + std::abs(prev.col - step.col) == 1);
            prev = step;
        }
    }

    // A blocked tile is treated as a wall (used later to close the gate).
    CHECK(!findPath(level.terrain, A3, E3, level.gate).has_value());
    auto reach = reachableCells(level.terrain, A3, level.gate);
    CHECK(reach.size() == 6); // A2 B2 A3 B3 A4 B4
    auto all = reachableCells(level.terrain, A3);
    CHECK(all.size() == 10);  // every floor tile of the training map
    CHECK(all.front() == A3);

    return finishChecks("task1_check");
}
