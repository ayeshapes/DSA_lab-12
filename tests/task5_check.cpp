// Task 5 console checks: seeded 7 x 7 maze carved by iterative DFS.
// Usage: task5_check [seed]   (prompts for the seed when none is given)
#include "check.hpp"
#include "maze.hpp"

#include <cstdlib>
#include <set>

using namespace relay;

static void printMaze(const MazeResult& m) {
    for (const std::string& row : m.terrain) {
        std::cout << "  ";
        for (char ch : row) std::cout << ch << ' ';
        std::cout << '\n';
    }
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
    std::cout << "Seed " << seed << '\n';

    // One generator seeded once and reused across attempts.
    std::mt19937 rng(static_cast<std::mt19937::result_type>(seed));
    for (int attempt = 1; attempt <= 3; ++attempt) {
        const MazeResult m = carveMaze(rng);
        std::cout << "Attempt " << attempt << ": rooms visited " << m.roomsVisited
                  << ", passages " << m.passagesCarved << ", reachable floor "
                  << m.reachableFloor << (m.valid ? "  [valid]" : "  [INVALID]") << '\n';
        printMaze(m);
        CHECK(m.valid);
    }

    // Structure of any single maze.
    std::mt19937 one(static_cast<std::mt19937::result_type>(seed));
    const MazeResult m = carveMaze(one);
    CHECK(rowCount(m.terrain) == 7 && colCount(m.terrain) == 7);
    CHECK(m.roomsVisited == 9 && m.passagesCarved == 8 && m.reachableFloor == 17);
    int floors = 0;
    for (int r = 0; r < 7; ++r) {
        for (int c = 0; c < 7; ++c) {
            const bool border = r == 0 || c == 0 || r == 6 || c == 6;
            if (border) CHECK(m.terrain[r][c] == '#');          // outer border intact
            if (m.terrain[r][c] == '.') ++floors;
            if (r % 2 == 1 && c % 2 == 1) CHECK(m.terrain[r][c] == '.'); // all 9 rooms
            if (r % 2 == 0 && c % 2 == 0) CHECK(m.terrain[r][c] == '#'); // pillars stay walls
        }
    }
    CHECK(floors == 17);

    // Same seed -> identical layout in the same build; the sequence of
    // attempts from one generator is reproducible too.
    std::mt19937 a(static_cast<std::mt19937::result_type>(seed));
    std::mt19937 b(static_cast<std::mt19937::result_type>(seed));
    for (int i = 0; i < 5; ++i) CHECK(carveMaze(a).terrain == carveMaze(b).terrain);
    std::cout << "Same seed twice: identical layouts\n";

    // Many seeds: always valid, and layouts actually vary.
    std::set<Terrain> layouts;
    bool allValid = true;
    for (unsigned s = 1; s <= 1000; ++s) {
        std::mt19937 g(s);
        const MazeResult r = carveMaze(g);
        allValid = allValid && r.valid;
        layouts.insert(r.terrain);
    }
    CHECK(allValid);
    CHECK(layouts.size() > 5); // only 3 x 3 rooms, so few distinct mazes exist
    std::cout << "Seeds 1..1000: all valid = " << (allValid ? "yes" : "NO")
              << ", distinct layouts = " << layouts.size() << '\n';

    return finishChecks("task5_check");
}
