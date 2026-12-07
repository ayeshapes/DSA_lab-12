#include "relay_core.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <queue>
#include <sstream>

namespace relay {

// ===================== Task 1 =====================

const char* robotName(Robot robot) {
    switch (robot) {
        case Robot::Engineer: return "Engineer";
        case Robot::Scout: return "Scout";
        case Robot::Runner: return "Runner";
    }
    return "?";
}

Cell startOf(const Level& level, Robot robot) {
    switch (robot) {
        case Robot::Engineer: return level.engineer;
        case Robot::Scout: return level.scout;
        case Robot::Runner: return level.runner;
    }
    return level.runner;
}

int rowCount(const Terrain& terrain) { return static_cast<int>(terrain.size()); }

int colCount(const Terrain& terrain) {
    return terrain.empty() ? 0 : static_cast<int>(terrain[0].size());
}

bool inBounds(const Terrain& terrain, Cell cell) {
    return cell.row >= 0 && cell.row < rowCount(terrain) &&
           cell.col >= 0 && cell.col < colCount(terrain);
}

bool isFloor(const Terrain& terrain, Cell cell) {
    return inBounds(terrain, cell) && terrain[cell.row][cell.col] != '#';
}

std::string cellName(Cell cell) {
    std::string name;
    name += static_cast<char>('A' + cell.col);
    name += std::to_string(cell.row + 1);
    return name;
}

std::optional<Cell> parseCell(const std::string& name) {
    if (name.size() < 2 || !std::isalpha(static_cast<unsigned char>(name[0]))) {
        return std::nullopt;
    }
    for (std::size_t i = 1; i < name.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(name[i]))) return std::nullopt;
    }
    const int col = std::toupper(static_cast<unsigned char>(name[0])) - 'A';
    const int row = std::atoi(name.c_str() + 1) - 1;
    return Cell{row, col};
}

namespace {

// Neighbour order is fixed: up, right, down, left.
constexpr int kDeltaRow[4] = {-1, 0, 1, 0};
constexpr int kDeltaCol[4] = {0, 1, 0, -1};

struct BfsResult {
    std::vector<std::vector<bool>> visited;
    std::vector<std::vector<Cell>> parent;
    std::vector<Cell> order; // cells in the order they were enqueued
};

// Plain FIFO BFS. Cells are marked visited when enqueued and the parent is
// recorded at that moment. Stops early once `goal` has been enqueued.
BfsResult runBfs(const Terrain& terrain, Cell start, std::optional<Cell> blocked,
                 std::optional<Cell> goal) {
    BfsResult out;
    out.visited.assign(rowCount(terrain), std::vector<bool>(colCount(terrain), false));
    out.parent.assign(rowCount(terrain), std::vector<Cell>(colCount(terrain), Cell{-1, -1}));

    std::queue<Cell> frontier;
    frontier.push(start);
    out.visited[start.row][start.col] = true;
    out.order.push_back(start);

    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (int d = 0; d < 4; ++d) {
            const Cell next{current.row + kDeltaRow[d], current.col + kDeltaCol[d]};
            if (!isFloor(terrain, next)) continue;
            if (blocked && next == *blocked) continue;
            if (out.visited[next.row][next.col]) continue;
            out.visited[next.row][next.col] = true;
            out.parent[next.row][next.col] = current;
            out.order.push_back(next);
            if (goal && next == *goal) return out;
            frontier.push(next);
        }
    }
    return out;
}

} // namespace

std::optional<std::vector<Cell>> findPath(
    const Terrain& terrain, Cell start, Cell goal, std::optional<Cell> blocked) {
    if (!isFloor(terrain, start) || !isFloor(terrain, goal)) return std::nullopt;
    if (blocked && *blocked == goal) return std::nullopt;
    if (start == goal) return std::vector<Cell>{}; // zero moves

    const BfsResult bfs = runBfs(terrain, start, blocked, goal);
    if (!bfs.visited[goal.row][goal.col]) return std::nullopt;

    std::vector<Cell> route;
    for (Cell at = goal; !(at == start); at = bfs.parent[at.row][at.col]) {
        route.push_back(at);
    }
    std::reverse(route.begin(), route.end()); // start tile is omitted
    return route;
}

std::optional<std::vector<Cell>> findPath(const Level& level, Cell start, Cell goal) {
    return findPath(level.terrain, start, goal, std::nullopt);
}

std::vector<Cell> reachableCells(
    const Terrain& terrain, Cell start, std::optional<Cell> blocked) {
    if (!isFloor(terrain, start)) return {};
    return runBfs(terrain, start, blocked, std::nullopt).order;
}

} // namespace relay
