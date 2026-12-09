// Task 8 console checks: mouse planning logic (selection, destination clicks,
// pixel -> cell conversion, Wait, Clear Plan). Same Game calls the window uses.
#include "check.hpp"
#include "game.hpp"

using namespace relay;

namespace {

Cell at(const char* name) { return *parseCell(name); }

void click(Game& g, const char* name, bool force = false) { g.clickCell(at(name), force); }

} // namespace

int main() {
    // ---------- pixel -> board cell ----------
    {
        const float ox = 60, oy = 95, tile = 96; // 5 x 5 fixed map
        auto first = pixelToCell(ox + 1, oy + 1, ox, oy, tile, 5, 5);
        auto last = pixelToCell(ox + 5 * tile - 1, oy + 5 * tile - 1, ox, oy, tile, 5, 5);
        CHECK(first && *first == Cell({0, 0}));
        CHECK(last && *last == Cell({4, 4}));
        auto middle = pixelToCell(ox + 2 * tile + 5, oy + 3 * tile + 5, ox, oy, tile, 5, 5);
        CHECK(middle && *middle == Cell({3, 2})); // column from x, row from y
        CHECK(!pixelToCell(ox - 1, oy + 10, ox, oy, tile, 5, 5));          // left of the board
        CHECK(!pixelToCell(ox + 10, oy - 1, ox, oy, tile, 5, 5));          // above
        CHECK(!pixelToCell(ox + 5 * tile, oy + 10, ox, oy, tile, 5, 5));   // right edge is outside
        CHECK(!pixelToCell(ox + 10, oy + 5 * tile, ox, oy, tile, 5, 5));   // bottom edge is outside
        CHECK(!pixelToCell(900, 500, ox, oy, tile, 5, 5));                 // in the side panel
        // 7 x 7 board, tile 80: every tile's centre maps back to itself.
        bool allMatch = true;
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 7; ++c) {
                const auto cell = pixelToCell(ox + (c + 0.5f) * 80, oy + (r + 0.5f) * 80, ox, oy, 80, 7, 7);
                allMatch = allMatch && cell && *cell == Cell({r, c});
            }
        }
        CHECK(allMatch);
    }

    // ---------- rebuild the Task 4 plan with clicks ----------
    {
        Game g;
        CHECK(!g.selected());
        click(g, "B2");                               // nothing selected: ignored
        CHECK(g.editor().commands(Robot::Engineer).empty());

        click(g, "A2");                               // select Engineer
        CHECK(g.selected() && *g.selected() == Robot::Engineer);
        click(g, "B2");                               // destination
        CHECK(g.addWait());
        CHECK(g.addWait());
        click(g, "A2");                               // own start tile is a destination now
        CHECK(g.selected() && *g.selected() == Robot::Engineer);

        click(g, "A4");                               // another robot: switch selection
        CHECK(g.selected() && *g.selected() == Robot::Scout);
        click(g, "B4");

        click(g, "A3");                               // Runner
        CHECK(g.selected() && *g.selected() == Robot::Runner);
        click(g, "E3");                               // BFS route B3, C3, D3, E3

        const Plans expected = trainingPlan();
        CHECK(g.editor().plans().engineer == expected.engineer);
        CHECK(g.editor().plans().scout == expected.scout);
        CHECK(g.editor().plans().runner == expected.runner);

        // Selecting the current endpoint adds zero moves.
        const std::size_t before = g.editor().commands(Robot::Runner).size();
        click(g, "E3");
        CHECK(g.editor().commands(Robot::Runner).size() == before);

        // A wall is rejected and the existing commands stay intact.
        click(g, "C2");
        CHECK(g.editor().plans().runner == expected.runner);

        // Clear Plan empties only the selected robot's list.
        CHECK(g.clearPlan());
        CHECK(g.editor().commands(Robot::Runner).empty());
        CHECK(g.editor().plans().engineer == expected.engineer);
        CHECK(g.editor().plans().scout == expected.scout);
    }

    // ---------- Shift+click forces a destination on another robot's tile ----------
    {
        Game g;
        click(g, "A2");                               // Engineer
        click(g, "A3", true);                         // Runner's tile as destination
        CHECK(g.selected() && *g.selected() == Robot::Engineer);
        CHECK(g.editor().commands(Robot::Engineer).size() == 1);
        CHECK(*g.editor().commands(Robot::Engineer)[0] == at("A3"));
        g.deselect();
        CHECK(!g.selected());
    }

    // ---------- routes start from the planned endpoint ----------
    {
        Game g;
        click(g, "A3");                               // Runner
        click(g, "B3");
        click(g, "D3");
        const auto& runner = g.editor().commands(Robot::Runner);
        CHECK(runner.size() == 3);
        CHECK(*runner[0] == at("B3") && *runner[1] == at("C3") && *runner[2] == at("D3"));
        CHECK(g.editor().plannedEnd(Robot::Runner) == at("D3"));
    }

    // ---------- switching levels clears plans ----------
    {
        Game g;
        click(g, "A3");
        click(g, "E3");
        CHECK(!g.editor().commands(Robot::Runner).empty());
        CHECK(g.generate(12345));
        CHECK(g.source() == MapSource::Generated);
        CHECK(!g.selected());
        for (int i = 0; i < robotCount; ++i) CHECK(g.editor().commands(static_cast<Robot>(i)).empty());
        g.loadFixed();
        CHECK(g.source() == MapSource::Fixed);
    }

    // ---------- generated 7 x 7 board: route near the edge ----------
    {
        Game g;
        CHECK(g.generate(12345));
        const Level& lv = g.level();
        CHECK(rowCount(lv.terrain) == 7 && colCount(lv.terrain) == 7);
        const float ox = 60, oy = 95, tile = 80;
        // Click the pixel centre of the bottom-right-most floor tile.
        Cell edge{0, 0};
        for (int r = 0; r < 7; ++r)
            for (int c = 0; c < 7; ++c)
                if (isFloor(lv.terrain, {r, c}) && (r > edge.row || (r == edge.row && c > edge.col))) edge = {r, c};
        const Cell robotCell = lv.runner;
        g.clickCell(robotCell);                       // select the Runner
        CHECK(g.selected() && *g.selected() == Robot::Runner);
        const auto px = pixelToCell(ox + (edge.col + 0.5f) * tile, oy + (edge.row + 0.5f) * tile, ox, oy, tile, 7, 7);
        CHECK(px && *px == edge);
        g.clickCell(*px);
        CHECK(g.editor().plannedEnd(Robot::Runner) == edge);
        std::cout << "Edge tile " << cellName(edge) << " planned from Runner at " << cellName(robotCell)
                  << " (" << g.editor().commands(Robot::Runner).size() << " moves)\n";

        // Replay plan loads the validated winning commands.
        CHECK(g.loadReplayPlan());
        CHECK(!g.editor().commands(Robot::Runner).empty());
        g.loadFixed();
        CHECK(!g.loadReplayPlan()); // fixed map has no stored replay
    }

    return finishChecks("task8_check");
}
