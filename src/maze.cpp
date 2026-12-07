#include "maze.hpp"

namespace relay {

namespace {

constexpr int kDeltaRow[4] = {-1, 0, 1, 0}; // up, right, down, left
constexpr int kDeltaCol[4] = {0, 1, 0, -1};

} // namespace

MazeResult carveMaze(std::mt19937& rng) {
    MazeResult result;
    result.terrain.assign(mazeSize, std::string(mazeSize, '#'));
    std::vector<std::vector<bool>> visited(mazeSize, std::vector<bool>(mazeSize, false));

    // Rooms sit at odd row and column indices: (1,1) ... (5,5), nine in total.
    std::vector<Cell> stack;
    const Cell first{1, 1};
    result.terrain[first.row][first.col] = '.';
    visited[first.row][first.col] = true;
    result.roomsVisited = 1;
    stack.push_back(first);

    while (!stack.empty()) {
        const Cell top = stack.back();

        // Unvisited rooms exactly two tiles away. Staying inside rows and
        // columns 1..mazeSize-2 keeps the outer border intact.
        std::vector<Cell> candidates;
        for (int d = 0; d < 4; ++d) {
            const Cell next{top.row + 2 * kDeltaRow[d], top.col + 2 * kDeltaCol[d]};
            if (next.row < 1 || next.row > mazeSize - 2) continue;
            if (next.col < 1 || next.col > mazeSize - 2) continue;
            if (visited[next.row][next.col]) continue;
            candidates.push_back(next);
        }

        if (candidates.empty()) {
            stack.pop_back();
            continue;
        }

        // rng() % n (not std::uniform_int_distribution) so the layout for a
        // given seed does not depend on the standard library implementation.
        const Cell next = candidates[rng() % candidates.size()];
        const Cell between{(top.row + next.row) / 2, (top.col + next.col) / 2};
        result.terrain[between.row][between.col] = '.';
        result.terrain[next.row][next.col] = '.';
        visited[next.row][next.col] = true;
        ++result.roomsVisited;
        ++result.passagesCarved;
        stack.push_back(next);
    }

    result.reachableFloor = static_cast<int>(reachableCells(result.terrain, first).size());
    result.valid = result.roomsVisited == 9 && result.passagesCarved == 8 &&
                   result.reachableFloor == 17;
    return result;
}

} // namespace relay
