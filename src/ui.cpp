#include "ui.hpp"

#include "raylib.h"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace relay {

namespace {

constexpr int kBoardX = 60;
constexpr int kBoardY = 95;
constexpr int kPanelX = 660;
constexpr int kPanelW = 430;
constexpr int kMaxBoardPx = 560;
constexpr int kMaxTile = 96;

const Color kInk{35, 38, 46, 255};
const Color kMuted{110, 115, 125, 255};
const Color kWall{58, 62, 72, 255};
const Color kFloor{238, 236, 228, 255};
const Color kGrid{200, 197, 186, 255};
const Color kPlate{176, 208, 242, 255};
const Color kSwitch{244, 190, 215, 255};
const Color kExit{170, 222, 170, 255};
const Color kPark{214, 214, 220, 255};
const Color kGateColor{140, 92, 48, 255};
const Color kCoreColor{245, 200, 40, 255};
const Color kCartMoving{20, 150, 140, 255};
const Color kCartFrozen{70, 120, 190, 255};
const Color kBlocked{214, 40, 40, 255};

Color robotColor(Robot robot) {
    switch (robot) {
        case Robot::Engineer: return Color{40, 100, 200, 255};
        case Robot::Scout: return Color{200, 60, 140, 255};
        case Robot::Runner: return Color{230, 120, 20, 255};
    }
    return kInk;
}

const char* robotLetter(Robot robot) {
    switch (robot) {
        case Robot::Engineer: return "E";
        case Robot::Scout: return "S";
        case Robot::Runner: return "R";
    }
    return "?";
}

struct Layout {
    float tile = 80.0f;
    int rows = 0;
    int cols = 0;
};

Layout layoutFor(const Level& level) {
    Layout l;
    l.rows = rowCount(level.terrain);
    l.cols = colCount(level.terrain);
    const int biggest = std::max(l.rows, l.cols);
    l.tile = static_cast<float>(std::min(kMaxTile, kMaxBoardPx / std::max(1, biggest)));
    return l;
}

Vector2 centerOf(Cell cell, const Layout& l) {
    return {kBoardX + (cell.col + 0.5f) * l.tile, kBoardY + (cell.row + 0.5f) * l.tile};
}

Rectangle tileRect(Cell cell, const Layout& l) {
    return {kBoardX + cell.col * l.tile, kBoardY + cell.row * l.tile, l.tile, l.tile};
}

void drawCentered(const char* text, Vector2 center, int size, Color color) {
    const int w = MeasureText(text, size);
    DrawText(text, static_cast<int>(center.x) - w / 2, static_cast<int>(center.y) - size / 2,
             size, color);
}

// Word-wrapped text; returns the y just below the last line.
int drawWrapped(const std::string& text, int x, int y, int maxWidth, int size, Color color,
                int maxLines = 99) {
    std::string line;
    int lines = 0;
    std::size_t pos = 0;
    auto flush = [&]() {
        if (line.empty() || lines >= maxLines) return;
        DrawText(line.c_str(), x, y, size, color);
        y += size + 4;
        ++lines;
        line.clear();
    };
    while (pos <= text.size()) {
        std::size_t end = text.find(' ', pos);
        if (end == std::string::npos) end = text.size();
        const std::string word = text.substr(pos, end - pos);
        const std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && MeasureText(trial.c_str(), size) > maxWidth) {
            flush();
            line = word;
        } else {
            line = trial;
        }
        pos = end + 1;
    }
    flush();
    return y;
}

bool button(Rectangle r, const char* label, bool enabled = true,
            Color base = Color{225, 228, 235, 255}) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);
    Color fill = base;
    if (!enabled) fill = Color{235, 235, 238, 255};
    else if (hover) fill = Color{base.r > 30 ? static_cast<unsigned char>(base.r - 25) : base.r,
                                 base.g > 30 ? static_cast<unsigned char>(base.g - 25) : base.g,
                                 base.b > 30 ? static_cast<unsigned char>(base.b - 25) : base.b, 255};
    DrawRectangleRec(r, fill);
    DrawRectangleLinesEx(r, 1.0f, enabled ? kMuted : kGrid);
    drawCentered(label, {r.x + r.width / 2, r.y + r.height / 2}, 16, enabled ? kInk : kGrid);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void header(const char* text, int y) {
    DrawText(text, kPanelX, y, 14, kMuted);
    DrawLine(kPanelX + MeasureText(text, 14) + 8, y + 7, kPanelX + kPanelW, y + 7, kGrid);
}

std::string planText(const std::vector<Plans::Command>& list) {
    std::string text;
    for (const auto& c : list) {
        if (!text.empty()) text += ' ';
        text += c ? cellName(*c) : "Wait";
    }
    if (text.empty()) return "(empty)";
    if (text.size() > 40) text = text.substr(0, 37) + "...";
    return text;
}

// ============================ board ============================

void drawTiles(const Game& game, const Layout& l) {
    const Level& lv = game.level();
    const Simulation& sim = game.sim();

    for (int r = 0; r < l.rows; ++r) {
        for (int c = 0; c < l.cols; ++c) {
            const Cell cell{r, c};
            const Rectangle rect = tileRect(cell, l);
            if (!isFloor(lv.terrain, cell)) {
                DrawRectangleRec(rect, kWall);
                continue;
            }
            Color fill = kFloor;
            const char* label = nullptr;
            if (cell == lv.plate) { fill = kPlate; label = "plate"; }
            else if (cell == lv.switchTile) { fill = kSwitch; label = "switch"; }
            else if (cell == lv.exit) { fill = kExit; label = "exit"; }
            else if (cell == lv.cartParking) { fill = kPark; label = "park"; }
            DrawRectangleRec(rect, fill);
            DrawRectangleLinesEx(rect, 1.0f, kGrid);
            if (label) {
                DrawText(label, static_cast<int>(rect.x) + 5, static_cast<int>(rect.y) + 4, 12,
                         kMuted);
            }
        }
    }

    // Gate: solid brown with bars while closed, outline only while open.
    const Rectangle g = tileRect(lv.gate, l);
    if (sim.gateOpen()) {
        DrawRectangleLinesEx(Rectangle{g.x + 3, g.y + 3, g.width - 6, g.height - 6}, 3.0f, kGateColor);
        DrawText("open", static_cast<int>(g.x) + 5, static_cast<int>(g.y) + 4, 12, kGateColor);
    } else {
        DrawRectangleRec(Rectangle{g.x + 3, g.y + 3, g.width - 6, g.height - 6}, kGateColor);
        for (int i = 1; i <= 3; ++i) {
            const float bx = g.x + g.width * i / 4.0f;
            DrawLineEx({bx, g.y + 6}, {bx, g.y + g.height - 6}, 3.0f, Color{235, 215, 190, 255});
        }
        DrawText("gate", static_cast<int>(g.x) + 5, static_cast<int>(g.y) + 4, 12, WHITE);
    }

    // Core lies on its tile until the Runner collects it.
    if (!sim.runnerHasCore()) {
        const Vector2 c = centerOf(lv.core, l);
        DrawCircleV(c, l.tile * 0.15f, kCoreColor);
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), l.tile * 0.15f, kInk);
        DrawText("core", static_cast<int>(tileRect(lv.core, l).x) + 5,
                 static_cast<int>(tileRect(lv.core, l).y) + 4, 12, kMuted);
    }
}

void drawLabels(const Layout& l) {
    for (int c = 0; c < l.cols; ++c) {
        const std::string s(1, static_cast<char>('A' + c));
        drawCentered(s.c_str(), {kBoardX + (c + 0.5f) * l.tile, kBoardY - 14.0f}, 16, kMuted);
    }
    for (int r = 0; r < l.rows; ++r) {
        const std::string s = std::to_string(r + 1);
        drawCentered(s.c_str(), {kBoardX - 16.0f, kBoardY + (r + 0.5f) * l.tile}, 16, kMuted);
    }
}

void drawCart(const Game& game, const Layout& l) {
    const Simulation& sim = game.sim();
    const Rectangle t = tileRect(sim.cart(), l);
    const float inset = l.tile * 0.16f;
    const Rectangle body{t.x + inset, t.y + inset + 4, t.width - 2 * inset, t.height - 2 * inset - 12};
    const Color color = sim.cartFrozen() ? kCartFrozen : kCartMoving;
    DrawRectangleRounded(body, 0.25f, 6, color);
    drawCentered("C", {body.x + body.width / 2, body.y + body.height / 2}, static_cast<int>(l.tile * 0.34f), WHITE);
    const char* tag = sim.cartFrozen() ? "frozen" : "moving";
    drawCentered(tag, {t.x + t.width / 2, t.y + t.height - 9}, 12, color);
}

void drawRobots(const Game& game, const Layout& l) {
    const Simulation& sim = game.sim();
    for (int i = 0; i < robotCount; ++i) {
        const Robot robot = static_cast<Robot>(i);
        const Vector2 c = centerOf(sim.position(robot), l);
        const float radius = l.tile * 0.28f;
        DrawCircleV(c, radius, robotColor(robot));
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), radius, kInk);
        drawCentered(robotLetter(robot), c, static_cast<int>(l.tile * 0.30f), WHITE);
        if (robot == Robot::Runner && sim.runnerHasCore()) { // carrying the core
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), radius + 4, kCoreColor);
            DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), radius + 5, kCoreColor);
            DrawCircleV({c.x + radius * 0.8f, c.y - radius * 0.8f}, l.tile * 0.1f, kCoreColor);
        }
    }
}

void drawPlans(const Game& game, const Layout& l) {
    const Level& lv = game.level();
    for (int i = 0; i < robotCount; ++i) {
        const Robot robot = static_cast<Robot>(i);
        const bool chosen = game.selected() && *game.selected() == robot;
        Color color = robotColor(robot);
        color.a = chosen ? 255 : 110;
        const float shift = (i - 1) * 6.0f; // keep overlapping routes visible
        std::vector<Vector2> pts;
        Vector2 p = centerOf(startOf(lv, robot), l);
        pts.push_back({p.x + shift, p.y + shift});
        for (const auto& command : game.editor().commands(robot)) {
            if (!command) continue; // a Wait does not move
            p = centerOf(*command, l);
            pts.push_back({p.x + shift, p.y + shift});
        }
        for (std::size_t k = 1; k < pts.size(); ++k) {
            DrawLineEx(pts[k - 1], pts[k], chosen ? 4.0f : 3.0f, color);
            DrawCircleV(pts[k], 4.0f, color);
            if (chosen) {
                const std::string n = std::to_string(k);
                DrawText(n.c_str(), static_cast<int>(pts[k].x) + 5, static_cast<int>(pts[k].y) - 16, 13, kInk);
            }
        }
    }
    if (game.selected()) { // selection ring and planned endpoint
        const Robot robot = *game.selected();
        const Vector2 c = centerOf(game.sim().position(robot), l);
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), l.tile * 0.28f + 7, kInk);
        DrawCircleLines(static_cast<int>(c.x), static_cast<int>(c.y), l.tile * 0.28f + 8, kInk);
        const Rectangle end = tileRect(game.editor().plannedEnd(robot), l);
        DrawRectangleLinesEx(Rectangle{end.x + 2, end.y + 2, end.width - 4, end.height - 4}, 3.0f, robotColor(robot));
    }
}

void drawHover(const Layout& l) {
    const auto cell = pixelToCell(static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY()),
                                  kBoardX, kBoardY, l.tile, l.rows, l.cols);
    if (!cell) return;
    DrawRectangleLinesEx(tileRect(*cell, l), 2.0f, Color{60, 60, 60, 120});
}

void drawBlocked(const Game& game, const Layout& l) {
    for (const ActionRecord& a : game.blockedLastTick()) {
        const Rectangle r = tileRect(a.target, l);
        DrawRectangleRec(r, Color{214, 40, 40, 60});
        DrawRectangleLinesEx(r, 4.0f, kBlocked);
        DrawRectangle(static_cast<int>(r.x), static_cast<int>(r.y + r.height) - 18,
                      static_cast<int>(r.width), 18, kBlocked); // cause label on a red strip
        DrawText(a.reason.c_str(), static_cast<int>(r.x) + 4, static_cast<int>(r.y + r.height) - 15, 12, WHITE);
    }
}

// ============================ panel ============================

void drawMapControls(Game& game, UiState& ui) {
    header("MAP", 20);
    if (button({static_cast<float>(kPanelX), 40, 110, 30}, "Fixed map")) game.loadFixed();

    DrawText("Seed", kPanelX + 124, 48, 16, kInk);
    const Rectangle box{static_cast<float>(kPanelX + 170), 40, 110, 30};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        ui.seedFocused = CheckCollisionPointRec(GetMousePosition(), box);
    }
    DrawRectangleRec(box, WHITE);
    DrawRectangleLinesEx(box, ui.seedFocused ? 2.0f : 1.0f, ui.seedFocused ? robotColor(Robot::Engineer) : kMuted);
    DrawText(ui.seedText.c_str(), static_cast<int>(box.x) + 8, 47, 18, kInk);
    if (ui.seedFocused) {
        for (int key = GetCharPressed(); key > 0; key = GetCharPressed()) {
            if (key >= '0' && key <= '9' && ui.seedText.size() < 9) ui.seedText.push_back(static_cast<char>(key));
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !ui.seedText.empty()) {
            ui.seedText.pop_back();
        }
    }
    const bool enter = ui.seedFocused && IsKeyPressed(KEY_ENTER);
    if (button({static_cast<float>(kPanelX + 292), 40, 110, 30}, "Generate") || enter) {
        const unsigned seed = ui.seedText.empty()
                                  ? 0u
                                  : static_cast<unsigned>(std::strtoul(ui.seedText.c_str(), nullptr, 10));
        game.generate(seed);
    }
    drawWrapped(game.status(), kPanelX, 80, kPanelW, 14, kInk, 2);
}

void drawStateLines(const Game& game, int y) {
    const Simulation& sim = game.sim();
    header("STATE", y);
    y += 22;
    std::string line = "Tick " + std::to_string(sim.tick()) + " / " + std::to_string(tickLimit);
    line += "     Mode: " + std::string(modeName(game.mode()));
    DrawText(line.c_str(), kPanelX, y, 18, kInk);
    y += 24;
    std::string outcome = "in progress";
    if (sim.result() == ReplayResult::Delivered) outcome = "DELIVERED - mission won";
    else if (sim.result() == ReplayResult::Failed) outcome = "FAILED - deadline reached";
    else if (sim.tick() == 0) outcome = "not started";
    const Color outcomeColor = sim.result() == ReplayResult::Delivered ? Color{30, 130, 50, 255}
                               : sim.result() == ReplayResult::Failed ? kBlocked : kInk;
    DrawText(("Outcome: " + outcome).c_str(), kPanelX, y, 16, outcomeColor);
    y += 22;
    DrawText(sim.gateOpen() ? "Gate: open (Engineer on plate)" : "Gate: closed", kPanelX, y, 16, kInk);
    y += 22;
    const std::string cart = std::string("Cart: ") + (sim.cartFrozen() ? "frozen" : "moving") +
                             " at " + cellName(sim.cart());
    DrawText(cart.c_str(), kPanelX, y, 16, sim.cartFrozen() ? kCartFrozen : kCartMoving);
    y += 22;
    const std::string core = sim.runnerHasCore() ? "Core: carried by the Runner"
                                                 : "Core: on the floor at " + cellName(game.level().core);
    DrawText(core.c_str(), kPanelX, y, 16, sim.runnerHasCore() ? Color{170, 120, 0, 255} : kInk);
}


void drawPlanRows(Game& game, int y) {
    header("PLANS (one row per robot)", y);
    y += 22;
    for (int i = 0; i < robotCount; ++i) {
        const Robot robot = static_cast<Robot>(i);
        const Rectangle row{static_cast<float>(kPanelX), static_cast<float>(y), static_cast<float>(kPanelW), 44.0f};
        const bool chosen = game.selected() && *game.selected() == robot;
        DrawRectangleRec(row, chosen ? Color{255, 244, 200, 255} : Color{246, 246, 248, 255});
        DrawRectangleLinesEx(row, chosen ? 2.0f : 1.0f, chosen ? robotColor(robot) : kGrid);
        DrawCircleV({row.x + 18, row.y + 22}, 12, robotColor(robot));
        drawCentered(robotLetter(robot), {row.x + 18, row.y + 22}, 14, WHITE);
        DrawText(robotName(robot), static_cast<int>(row.x) + 38, static_cast<int>(row.y) + 5, 15, kInk);
        const std::string next = "next: " + game.nextCommand(robot);
        DrawText(next.c_str(), static_cast<int>(row.x + row.width) - MeasureText(next.c_str(), 14) - 8,
                 static_cast<int>(row.y) + 6, 14, kMuted);
        DrawText(planText(game.editor().commands(robot)).c_str(), static_cast<int>(row.x) + 38,
                 static_cast<int>(row.y) + 24, 14, kMuted);
        if (CheckCollisionPointRec(GetMousePosition(), row) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            game.select(robot);
        }
        y += 50;
    }
    const bool haveSel = game.selected().has_value();
    const bool editable = game.canEdit();
    if (button({static_cast<float>(kPanelX), static_cast<float>(y), 90, 30}, "Wait", haveSel && editable)) game.addWait();
    if (button({static_cast<float>(kPanelX + 100), static_cast<float>(y), 110, 30}, "Clear Plan", haveSel && editable)) game.clearPlan();
    if (button({static_cast<float>(kPanelX + 220), static_cast<float>(y), 130, 30}, "Load replay",
               editable && game.source() == MapSource::Generated)) {
        game.loadReplayPlan();
    }
}

void drawPlayback(Game& game, int y) {
    header("PLAYBACK", y);
    y += 22;
    const Mode m = game.mode();
    const bool canRun = m == Mode::Planning || m == Mode::Paused;
    if (button({static_cast<float>(kPanelX), static_cast<float>(y), 90, 32}, m == Mode::Paused ? "Resume" : "Run",
               canRun, Color{190, 230, 195, 255})) game.run();
    if (button({static_cast<float>(kPanelX + 100), static_cast<float>(y), 90, 32}, "Pause", m == Mode::Running,
               Color{250, 225, 170, 255})) game.pause();
    if (button({static_cast<float>(kPanelX + 200), static_cast<float>(y), 90, 32}, "Step", canRun)) game.step();
    if (button({static_cast<float>(kPanelX + 300), static_cast<float>(y), 90, 32}, "Reset", true,
               Color{245, 200, 200, 255})) game.reset();
    DrawText("Space run/pause   N step   R reset", kPanelX, y + 42, 13, kMuted);
}

void drawEvents(const Game& game, int y) {
    header("RECENT EVENTS", y);
    y += 22;
    const auto& events = game.events();
    const std::size_t first = events.size() > 5 ? events.size() - 5 : 0;
    if (events.empty()) DrawText("(none yet)", kPanelX, y, 13, kMuted);
    for (std::size_t i = first; i < events.size(); ++i) {
        const bool blocked = events[i].text.find("blocked") != std::string::npos;
        y = drawWrapped(events[i].text, kPanelX, y, kPanelW, 12, blocked ? kBlocked : kInk, 1);
    }
}

} // namespace

void uiFrame(Game& game, UiState& ui) {
    const Layout l = layoutFor(game.level());

    // ---- input ----
    game.update(GetFrameTime()); // accumulate frame time; one tick per 0.5 s while running
    if (!ui.seedFocused) {
        if (IsKeyPressed(KEY_SPACE)) {
            if (game.mode() == Mode::Running) game.pause(); else game.run();
        }
        if (IsKeyPressed(KEY_N)) game.step();
        if (IsKeyPressed(KEY_R)) game.reset();
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // Ignore clicks outside the board; otherwise convert pixels to row/column.
        const auto cell = pixelToCell(static_cast<float>(GetMouseX()), static_cast<float>(GetMouseY()),
                                      kBoardX, kBoardY, l.tile, l.rows, l.cols);
        if (cell) game.clickCell(*cell, IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT));
    }
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) game.deselect();

    // ---- draw ----
    ClearBackground(Color{250, 249, 245, 255});
    DrawText("Core Relay", kBoardX, 24, 30, kInk);
    const std::string mapInfo = game.source() == MapSource::Fixed
        ? std::string("fixed training map")
        : "generated map - seed " + std::to_string(game.seed()) + ", accepted attempt " +
              std::to_string(game.acceptedAttempt());
    DrawText(mapInfo.c_str(), kBoardX + 190, 34, 16, kMuted);

    drawLabels(l);
    drawTiles(game, l);
    drawPlans(game, l);
    drawCart(game, l);
    drawRobots(game, l);
    drawBlocked(game, l);
    drawHover(l);

    const int boardBottom = kBoardY + static_cast<int>(l.rows * l.tile);
    DrawText("E Engineer   S Scout   R Runner   C cart (green moving, blue frozen)   yellow = core",
             kBoardX - 20, boardBottom + 12, 13, kMuted);
    DrawText("Click a robot, then a tile. Shift+click forces a destination. Right-click deselects.",
             kBoardX - 20, boardBottom + 30, 13, kMuted);

    drawMapControls(game, ui);
    drawStateLines(game, 130);
    drawPlanRows(game, 275);
    drawPlayback(game, 490);
    drawEvents(game, 578);
}

} // namespace relay
