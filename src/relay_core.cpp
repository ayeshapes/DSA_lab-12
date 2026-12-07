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

// ===================== Task 2: plans =====================

namespace {

int indexOf(Robot robot) { return static_cast<int>(robot); }

} // namespace

std::vector<Plans::Command>& commandsOf(Plans& plans, Robot robot) {
    switch (robot) {
        case Robot::Engineer: return plans.engineer;
        case Robot::Scout: return plans.scout;
        case Robot::Runner: return plans.runner;
    }
    return plans.runner;
}

const std::vector<Plans::Command>& commandsOf(const Plans& plans, Robot robot) {
    switch (robot) {
        case Robot::Engineer: return plans.engineer;
        case Robot::Scout: return plans.scout;
        case Robot::Runner: return plans.runner;
    }
    return plans.runner;
}

PlanEditor::PlanEditor(const Level& level) : level_(level) {}

PlanEditor::PlanEditor(const Level& level, const Plans& initial)
    : level_(level), plans_(initial) {}

Cell PlanEditor::plannedEnd(Robot robot) const {
    const auto& list = commandsOf(plans_, robot);
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (*it) return **it; // last Move; Waits do not change the position
    }
    return startOf(level_, robot);
}

bool PlanEditor::appendDestination(Robot robot, Cell goal) {
    const auto route = findPath(level_, plannedEnd(robot), goal);
    if (!route) return false;                 // wall, out of bounds, unreachable
    auto& list = commandsOf(plans_, robot);
    for (Cell step : *route) list.push_back(step); // each coordinate is one Move
    return true;                              // zero-length route adds nothing
}

void PlanEditor::appendWait(Robot robot) {
    commandsOf(plans_, robot).push_back(std::nullopt);
}

void PlanEditor::clear(Robot robot) { commandsOf(plans_, robot).clear(); }

void PlanEditor::clearAll() { plans_ = Plans{}; }

const std::vector<Plans::Command>& PlanEditor::commands(Robot robot) const {
    return commandsOf(plans_, robot);
}

// ===================== Task 2: command execution =====================

bool Simulation::gateOpen() const { return pos_[indexOf(Robot::Engineer)] == level_.plate; }

Cell Simulation::position(Robot robot) const { return pos_[indexOf(robot)]; }

const CommandQueue& Simulation::queue(Robot robot) const { return queues_[indexOf(robot)]; }

std::string Simulation::blockedReason(Robot robot, Cell target) const {
    const Cell from = pos_[indexOf(robot)];
    if (!inBounds(level_.terrain, target)) return "out of bounds";
    if (std::abs(from.row - target.row) + std::abs(from.col - target.col) != 1) {
        return "not adjacent";
    }
    if (!isFloor(level_.terrain, target)) return "wall";
    for (int i = 0; i < robotCount; ++i) {
        if (i != indexOf(robot) && pos_[i] == target) {
            return std::string("occupied by ") + robotName(static_cast<Robot>(i));
        }
    }
    if (cart_ == target) return "occupied by cart";
    if (target == level_.gate && !gateOpen()) return "closed gate";
    return "";
}

void Simulation::applyTileEffects(Robot robot) {
    const Cell at = pos_[indexOf(robot)];
    if (robot == Robot::Scout && at == level_.switchTile) frozen_ = true;
    if (robot == Robot::Runner) {
        if (at == level_.core) hasCore_ = true;
        if (at == level_.exit && hasCore_) delivered_ = true;
    }
    // The gate needs no stored state: it is open exactly while the Engineer
    // stands on the plate, so leaving closes it immediately.
}

ActionRecord Simulation::executeFront(Robot robot) {
    const int i = indexOf(robot);
    ActionRecord record;
    record.robot = robot;
    record.from = pos_[i];
    record.target = pos_[i];

    CommandQueue& q = queues_[i];
    if (q.empty()) {
        record.kind = ActionKind::Idle; // stay put, queue stays empty
        return record;
    }
    if (!q.front()) {
        q.pop_front();
        record.kind = ActionKind::Wait;
        return record;
    }

    const Cell target = *q.front();
    record.target = target;
    const std::string reason = blockedReason(robot, target);
    if (!reason.empty()) {
        record.kind = ActionKind::Blocked; // Move stays at the front for a retry
        record.reason = reason;
        return record;
    }
    pos_[i] = target;
    q.pop_front();
    record.kind = ActionKind::Move;
    applyTileEffects(robot);
    return record;
}

// ===================== Task 3: ticks =====================

Simulation::Simulation(const Level& level) : level_(level) { reset(); }

void Simulation::reset() {
    pos_ = {level_.engineer, level_.scout, level_.runner};
    cart_ = level_.cartParking;
    frozen_ = false;
    hasCore_ = false;
    delivered_ = false;
    tick_ = 0;
    result_ = ReplayResult::Running;
    history_.clear();
    for (auto& q : queues_) q.clear();
}

void Simulation::start(const Plans& plans) {
    reset();
    for (int i = 0; i < robotCount; ++i) {
        const auto& list = commandsOf(plans, static_cast<Robot>(i));
        queues_[i].assign(list.begin(), list.end());
    }
}

bool Simulation::robotAt(Cell cell) const {
    for (const Cell& p : pos_) {
        if (p == cell) return true;
    }
    return false;
}

namespace {

std::string frontName(const CommandQueue& q) {
    if (q.empty()) return "-";
    return q.front() ? cellName(*q.front()) : "Wait";
}

} // namespace

ReplayResult Simulation::stepTick() {
    if (result_ != ReplayResult::Running) return result_; // run is over

    ++tick_;
    TickLog log;
    log.tick = tick_;

    // Engineer, Scout, Runner in that order; each sees the earlier changes.
    for (int i = 0; i < robotCount; ++i) {
        log.actions[i] = executeFront(static_cast<Robot>(i));
    }

    if (delivered_) { // the Runner won: stop immediately, the cart does not move
        result_ = ReplayResult::Delivered;
    } else {
        if (!frozen_) {
            const Cell other = (cart_ == level_.cartParking) ? level_.exit : level_.cartParking;
            if (!robotAt(other)) { // stays put if occupied
                cart_ = other;
                log.cartMoved = true;
            }
        }
        if (tick_ >= tickLimit) result_ = ReplayResult::Failed; // deadline
    }

    log.positions = pos_;
    log.cart = cart_;
    log.cartFrozen = frozen_;
    log.gateOpen = gateOpen();
    log.hasCore = hasCore_;
    for (int i = 0; i < robotCount; ++i) log.nextCommand[i] = frontName(queues_[i]);
    log.result = result_;
    history_.push_back(log);
    return result_;
}

const char* resultName(ReplayResult result) {
    switch (result) {
        case ReplayResult::Running: return "Running";
        case ReplayResult::Delivered: return "Delivered";
        case ReplayResult::Failed: return "Failed";
    }
    return "?";
}

std::string describeAction(const ActionRecord& a) {
    std::ostringstream out;
    out << robotName(a.robot) << ' ';
    switch (a.kind) {
        case ActionKind::Move:
            out << "moves " << cellName(a.from) << "->" << cellName(a.target);
            break;
        case ActionKind::Wait:
            out << "waits at " << cellName(a.from);
            break;
        case ActionKind::Idle:
            out << "idle at " << cellName(a.from);
            break;
        case ActionKind::Blocked:
        {
            const bool byObstacle = a.reason == "closed gate" || a.reason == "wall";
            out << "at " << cellName(a.from) << ": " << cellName(a.target)
                << (byObstacle ? " blocked by " : " blocked: ") << a.reason
                << " (Move retained)";
        }
            break;
    }
    return out.str();
}

std::string formatTick(const TickLog& log) {
    std::ostringstream out;
    out << "Tick " << log.tick << '\n';
    for (int i = 0; i < robotCount; ++i) {
        out << "  " << describeAction(log.actions[i]) << "  [next: "
            << log.nextCommand[i] << "]\n";
    }
    out << "  Cart " << cellName(log.cart)
        << (log.cartFrozen ? " (frozen)" : (log.cartMoved ? " (moved)" : " (stayed)"))
        << " | Gate " << (log.gateOpen ? "open" : "closed")
        << " | Core " << (log.hasCore ? "carried" : "not collected")
        << " | Result " << resultName(log.result) << '\n';
    return out.str();
}

std::string renderBoard(const Simulation& sim) {
    const Level& lv = sim.level();
    const int rows = rowCount(lv.terrain);
    const int cols = colCount(lv.terrain);
    std::vector<std::string> grid = lv.terrain;
    auto put = [&](Cell c, char ch) { grid[c.row][c.col] = ch; };

    put(lv.plate, 'P');
    put(lv.switchTile, 'w');
    put(lv.exit, 'X');
    if (!sim.runnerHasCore()) put(lv.core, 'o');
    put(lv.gate, sim.gateOpen() ? 'g' : 'G');
    put(sim.cart(), 'C');
    put(sim.position(Robot::Engineer), 'E');
    put(sim.position(Robot::Scout), 'S');
    put(sim.position(Robot::Runner), 'R');

    std::ostringstream out;
    out << "    ";
    for (int c = 0; c < cols; ++c) out << static_cast<char>('A' + c) << ' ';
    out << '\n';
    for (int r = 0; r < rows; ++r) {
        out << "  " << (r + 1) << ' ';
        for (int c = 0; c < cols; ++c) out << grid[r][c] << ' ';
        out << '\n';
    }
    out << "  E/S/R robots  C cart  P plate  w switch  G/g closed/open gate"
           "  o core  X exit  # wall\n";
    return out.str();
}

} // namespace relay
