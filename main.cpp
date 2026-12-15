// raylib frontend: wires GenerationPool, Session, PuzzleCache and PuzzleLogger together.
// Run from the repository root so play/assets and data/ resolve.

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <exception>
#include <filesystem>
#include <format>
#include <future>
#include <optional>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "play/AttemptTimer.hpp"
#include "play/BoardNavigation.hpp"
#include "play/Terminal.hpp"
#include "play/GenerationPool.hpp"
#include "play/PuzzleCache.hpp"
#include "play/PuzzleLogger.hpp"

#include <raylib.h> // after engine headers: raylib defines color macros

using namespace kenken::play;
using namespace std::chrono_literals;
using AnySession = PuzzleCache::AnySession;
using Pending = std::variant<std::monostate, std::future<Session<PuzzleSize::x4>>,
                             std::future<Session<PuzzleSize::x5>>, std::future<Session<PuzzleSize::x6>>>;

// Palette from play/README.md.
constexpr Color kPage{5, 7, 6, 255};
constexpr Color kPanel{18, 24, 20, 255};
constexpr Color kNeon{85, 255, 115, 255};
constexpr Color kMint{168, 200, 176, 255};
constexpr Color kDim{130, 150, 138, 255};
constexpr Color kCell{12, 17, 14, 255};
constexpr Color kGridLine{42, 53, 46, 255};
constexpr Color kSelected{23, 58, 34, 255};
constexpr Color kKey{24, 33, 27, 255};
constexpr Color kRow{26, 35, 29, 255};
constexpr Color kError{255, 140, 120, 255};

// Layout at 1x, from the 2x mockups: 408 px board, 22 px gap, 282 px panel.
constexpr int kWidth = 920, kHeight = 780;
constexpr float kLeft = 104, kContent = 712;
constexpr float kBoardY = 182, kBoard = 408, kPanelX = kLeft + kBoard + 22, kPanelW = 282;

struct Fonts {
    Font regular, bold;
};
Fonts fonts;

Font loadFont(const char* name)
{
    std::vector<int> codepoints;
    for (int c = 32; c < 127; ++c)
        codepoints.push_back(c);
    for (int c : {0xD7, 0x2212, 0xF7, 0xB7}) // × − ÷ ·
        codepoints.push_back(c);
    auto path = std::filesystem::path("play/assets") / name;
    if (!std::filesystem::exists(path))
        path = std::filesystem::path(GetApplicationDirectory()) / ".." / "play/assets" / name;
    Font font = LoadFontEx(path.string().c_str(), 96, codepoints.data(), static_cast<int>(codepoints.size()));
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture, TEXTURE_FILTER_TRILINEAR);
    return font;
}

float textWidth(const Font& font, const std::string& s, float size)
{
    return MeasureTextEx(font, s.c_str(), size, 0).x;
}

void text(const Font& font, const std::string& s, float x, float y, float size, Color color)
{
    DrawTextEx(font, s.c_str(), {x, y}, size, 0, color);
}

void textCentered(const Font& font, const std::string& s, Rectangle r, float size, Color color)
{
    text(font, s, r.x + (r.width - textWidth(font, s, size)) / 2, r.y + (r.height - size) / 2, size, color);
}

bool hovered(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }
bool clicked(Rectangle r) { return hovered(r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }

void outlineButton(Rectangle r, const std::string& label, bool enabled = true)
{
    DrawRectangleRounded(r, 0.2f, 6, hovered(r) && enabled ? kKey : kPage);
    DrawRectangleRoundedLinesEx(r, 0.2f, 6, 1.5f, enabled ? kMint : kGridLine);
    textCentered(fonts.bold, label, r, 17, enabled ? kNeon : kDim);
}

void copyIcon(float x, float y, Color color)
{
    DrawRectangleLinesEx({x + 4, y + 4, 10, 12}, 1.5f, color);
    DrawLineEx({x, y + 12}, {x, y}, 1.5f, color);
    DrawLineEx({x, y}, {x + 10, y}, 1.5f, color);
}

void clipboardIcon(float x, float y, Color color)
{
    DrawRectangleLinesEx({x, y + 3, 14, 16}, 1.5f, color);
    DrawRectangle(static_cast<int>(x + 4), static_cast<int>(y), 6, 5, color);
    DrawLineEx({x + 7, y + 8}, {x + 7, y + 15}, 1.5f, color);
    DrawLineEx({x + 4, y + 12}, {x + 7, y + 15}, 1.5f, color);
    DrawLineEx({x + 10, y + 12}, {x + 7, y + 15}, 1.5f, color);
}

void chevron(float x, float y, Color color)
{
    DrawLineEx({x, y}, {x + 5, y + 5}, 1.5f, color);
    DrawLineEx({x + 5, y + 5}, {x + 10, y}, 1.5f, color);
}

std::string trim(std::string s)
{
    const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    return s;
}

bool validIdFormat(const std::string& id)
{
    return id.size() == 10 && id[0] == 'x' && id[1] >= '4' && id[1] <= '6' &&
           std::all_of(id.begin() + 2, id.end(), [](unsigned char c) { return c < 128 && std::isalnum(c); });
}

struct App {
    GenerationPool pool{2, 4};
    PuzzleCache cache{"data/puzzles"}; // creates data/ before the log opens
    PuzzleLogger log{"data/puzzle_log.db"};

    int size = 4;
    Difficulty level = Difficulty::Easy;
    Pending pending;

    std::optional<AnySession> active;
    std::string id;
    AttemptTimer timer;
    BoardNavigation navigation;
    CellRaw cursor{0, 0};
    double giveUpUntil = 0;
    std::string lastLoggedTime;

    std::vector<LogRow> recent;
    std::optional<std::chrono::milliseconds> best;

    bool showHistory = false;
    std::vector<LogRow> history;
    float scroll = 0;

    bool dialog = false;
    std::string input, checkedInput, dialogError;
    std::optional<AnySession> match;

    std::string status;
    double statusUntil = 0;

    void flash(std::string message, double seconds = 2.5)
    {
        status = std::move(message);
        statusUntil = GetTime() + seconds;
    }

    int boardSize() const
    {
        return std::visit([](const auto& s) { return static_cast<int>(s.size()); }, *active);
    }
    Difficulty boardLevel() const
    {
        return std::visit([](const auto& s) { return s.getDifficulty(); }, *active);
    }

    template <PuzzleSize S> bool submit()
    {
        auto ticket = pool.trySubmit<S>(level);
        if (ticket)
            pending = std::move(*ticket);
        return ticket.has_value();
    }

    bool generating() const { return !std::holds_alternative<std::monostate>(pending); }

    void restoreSelection()
    {
        if (active) {
            size = boardSize();
            level = boardLevel();
        }
    }

    // The current board and clock stay live while the next board generates.
    void request()
    {
        if (generating())
            return flash("A puzzle is already generating.");
        const bool queued = size == 4 ? submit<PuzzleSize::x4>()
                          : size == 5 ? submit<PuzzleSize::x5>()
                                      : submit<PuzzleSize::x6>();
        if (!queued) {
            restoreSelection();
            flash("The generator is busy. Try again.");
        }
    }

    void poll()
    {
        std::optional<AnySession> ready;
        bool done = false;
        std::visit([&](auto& future) {
            if constexpr (!std::is_same_v<std::decay_t<decltype(future)>, std::monostate>) {
                if (future.wait_for(0ms) != std::future_status::ready)
                    return;
                done = true;
                try {
                    ready.emplace(future.get());
                } catch (const std::exception& e) {
                    restoreSelection();
                    flash(std::format("Generation failed ({}). Press N to retry.", e.what()), 6);
                }
            }
        }, pending);
        if (done)
            pending = std::monostate{};
        if (ready)
            activate(std::move(*ready));
    }

    // Save before showing the ID and starting the clock. A replay passes its matched ID.
    void activate(AnySession session, std::string knownId = {})
    {
        giveUpUntil = 0;
        statusUntil = 0;
        active = std::move(session);
        id = std::move(knownId);
        if (id.empty())
            saveBoard();
        size = boardSize();
        level = boardLevel();
        cursor = {0, 0};
        navigation = std::visit([&](const auto& s) {
            return BoardNavigation(size, s.clues());
        }, *active);
        lastLoggedTime.clear();
        timer.start();
        refreshPanel();
    }

    void saveBoard()
    {
        try {
            id = std::visit([&](const auto& s) { return cache.store(s); }, *active);
        } catch (const std::exception& e) {
            id.clear();
            flash(std::format("Could not save this board: {}", e.what()), 6);
        }
    }

    void refreshPanel()
    {
        try {
            recent = log.recent(boardSize(), boardLevel());
            best = log.best(boardSize(), boardLevel());
        } catch (const std::exception& e) {
            flash(e.what(), 6);
        }
    }

    // op takes the Solution and returns its optional Action.
    template <class Op> void edit(Op op)
    {
        if (!active || timer.finished())
            return;
        const bool changed = std::visit([&](auto& s) { return op(s.answers()).has_value(); }, *active);
        if (changed)
            checkSolved();
    }

    void confirmGiveUp()
    {
        const double now = GetTime();
        if (now >= giveUpUntil) {
            giveUpUntil = now + 1.5;
            return;
        }
        giveUpUntil = 0;
        statusUntil = 0;
        std::visit([](auto& s) { s.giveUp(); }, *active);
        timer.finish();
    }

    void checkSolved()
    {
        const bool solved = std::visit([](const auto& s) { return s.isSolved(); }, *active);
        if (!solved || !timer.finish())
            return;
        const auto elapsed = timer.elapsed();
        if (id.empty())
            saveBoard(); // retry before logging
        if (id.empty())
            return;
        try {
            log.log(id, static_cast<std::size_t>(boardSize()), boardLevel(), elapsed);
            lastLoggedTime = formatTime(elapsed);
            refreshPanel();
        } catch (const std::exception& e) {
            flash(std::format("Could not log this solve: {}", e.what()), 6);
        }
    }

    void openHistory()
    {
        try {
            history = log.history();
        } catch (const std::exception& e) {
            flash(e.what(), 6);
        }
        scroll = 0;
        showHistory = true;
    }

    void openDialog()
    {
        dialog = true;
        input.clear();
        checkedInput = "\x01"; // force a check on the first frame
        dialogError.clear();
        match.reset();
    }

    void lookUp()
    {
        const auto wanted = trim(input);
        if (wanted == checkedInput)
            return;
        checkedInput = wanted;
        match.reset();
        dialogError.clear();
        if (wanted.empty())
            return;
        if (!validIdFormat(wanted)) {
            if (wanted.size() >= 10)
                dialogError = "IDs are x4, x5 or x6 and eight letters or digits.";
            return;
        }
        try {
            match = cache.replay(wanted);
            if (!match)
                dialogError = "No saved puzzle with that ID on this device.";
        } catch (const std::exception&) {
            dialogError = "That saved puzzle could not be read.";
        }
    }

    void playMatch()
    {
        pending = std::monostate{}; // A replay takes priority over queued generation.
        activate(std::move(*match), trim(input));
        dialog = false;
        showHistory = false;
    }
};

// ---------- drawing and input ----------

void header(App& app)
{
    const Rectangle paste{kLeft, 44, 138, 40};
    outlineButton(paste, "    Paste ID");
    clipboardIcon(paste.x + 18, paste.y + 9, kNeon);
    if (clicked(paste) && !app.dialog)
        app.openDialog();

    textCentered(fonts.bold, "kenken", {kLeft, 36, kContent, 56}, 56, kNeon);

    if (app.showHistory) {
        const Rectangle back{kLeft + kContent - 196, 44, 196, 40};
        outlineButton(back, "Back to puzzle");
        if (clicked(back) && !app.dialog)
            app.showHistory = false;
    } else {
        const Rectangle hist{kLeft + kContent - 135, 44, 135, 40};
        outlineButton(hist, "    History");
        DrawCircleLines(static_cast<int>(hist.x + 25), static_cast<int>(hist.y + 20), 8, kNeon);
        DrawLineEx({hist.x + 25, hist.y + 15}, {hist.x + 25, hist.y + 20}, 1.5f, kNeon);
        DrawLineEx({hist.x + 25, hist.y + 20}, {hist.x + 29, hist.y + 22}, 1.5f, kNeon);
        if (clicked(hist) && !app.dialog)
            app.openHistory();
    }
}

void controls(App& app)
{
    const bool live = !app.dialog && !app.generating();
    const Rectangle sizeBox{kLeft, 125, 98, 38};
    DrawRectangleRounded(sizeBox, 0.15f, 6, kPanel);
    DrawRectangleRoundedLinesEx(sizeBox, 0.15f, 6, 1, kGridLine);
    text(fonts.bold, std::format("{} × {}", app.size, app.size), sizeBox.x + 14, sizeBox.y + 10, 17, kMint);
    chevron(sizeBox.x + 76, sizeBox.y + 17, kMint);
    if (live && clicked(sizeBox)) {
        app.size = app.size == 6 ? 4 : app.size + 1;
        app.request();
    }

    const Rectangle levelBox{kLeft + 108, 125, 144, 38};
    DrawRectangleRounded(levelBox, 0.15f, 6, kPanel);
    DrawRectangleRoundedLinesEx(levelBox, 0.15f, 6, 1, kGridLine);
    text(fonts.bold, difficultyName(app.level), levelBox.x + 14, levelBox.y + 10, 17, kMint);
    chevron(levelBox.x + 122, levelBox.y + 17, kMint);
    if (live && clicked(levelBox)) {
        app.level = app.level == Difficulty::Difficult ? Difficulty::Easy
                                                       : static_cast<Difficulty>(static_cast<int>(app.level) + 1);
        app.request();
    }

    if (!app.id.empty()) {
        text(fonts.regular, app.id, kLeft + 280, 134, 17, kDim);
        const float iconX = kLeft + 280 + textWidth(fonts.regular, app.id, 17) + 10;
        copyIcon(iconX, 135, kDim);
        if (live && clicked({iconX - 4, 128, 24, 28})) {
            SetClipboardText(app.id.c_str());
            app.flash("Copied " + app.id);
        }
    }

    const auto clock = formatTime(app.timer.elapsed());
    const float clockW = textWidth(fonts.bold, clock, 28);
    text(fonts.bold, clock, kLeft + kContent - clockW, 129, 28, kNeon);
    const float cx = kLeft + kContent - clockW - 22, cy = 145;
    DrawCircleLines(static_cast<int>(cx), static_cast<int>(cy), 10, kNeon);
    DrawLineEx({cx, cy}, {cx + 4, cy - 5}, 2, kNeon);
    DrawLineEx({cx - 3, cy - 14}, {cx + 3, cy - 14}, 2, kNeon);
}

void board(App& app)
{
    if (!app.active) {
        DrawRectangleRec({kLeft, kBoardY, kBoard, kBoard}, kCell);
        DrawRectangleLinesEx({kLeft, kBoardY, kBoard, kBoard}, 3, kGridLine);
        textCentered(fonts.regular, "Generating your first puzzle...", {kLeft, kBoardY, kBoard, kBoard}, 17, kDim);
        return;
    }
    const int n = app.boardSize();
    const float cs = kBoard / n;
    const auto& clues = *std::visit([](const auto& s) { return &s.clues(); }, *app.active);
    const auto& nav = app.navigation;

    const bool editable = !app.timer.finished() && !app.dialog && !app.showHistory;
    for (int x = 0; x < n; ++x)
        for (int y = 0; y < n; ++y) {
            const Rectangle r{kLeft + y * cs, kBoardY + x * cs, cs, cs};
            const bool sel = editable && x == app.cursor.x && y == app.cursor.y;
            const bool sameCage = editable && nav.cageAt({x, y}) == nav.cageAt(app.cursor);
            DrawRectangleRec(r, sel ? kSelected : sameCage ? Color{16, 34, 23, 255} : kCell);
            DrawRectangleLinesEx(r, 1, kGridLine);
            if (editable && clicked(r)) {
                app.cursor.x = x;
                app.cursor.y = y;
            }
        }

    // Heavy edges wherever neighbouring cells belong to different cages.
    for (int x = 0; x < n; ++x)
        for (int y = 0; y < n; ++y) {
            const float left = kLeft + y * cs, top = kBoardY + x * cs;
            if (y + 1 < n && nav.cageAt({x, y}) != nav.cageAt({x, y + 1}))
                DrawLineEx({left + cs, top}, {left + cs, top + cs}, 3, kMint);
            if (x + 1 < n && nav.cageAt({x, y}) != nav.cageAt({x + 1, y}))
                DrawLineEx({left, top + cs}, {left + cs, top + cs}, 3, kMint);
        }
    DrawRectangleLinesEx({kLeft - 2, kBoardY - 2, kBoard + 4, kBoard + 4}, 4, kMint);

    if (editable)
        DrawRectangleLinesEx({kLeft + app.cursor.y * cs + 4, kBoardY + app.cursor.x * cs + 4, cs - 8, cs - 8}, 3, kNeon);

    for (const auto& clue : clues) {
        const auto first = *std::min_element(clue.cells.begin(), clue.cells.end(), [](CellRaw a, CellRaw b) {
            return a.x != b.x ? a.x < b.x : a.y < b.y;
        });
        const char* symbol = clue.operation == Operation::Addition         ? "+"
                           : clue.operation == Operation::Subtraction      ? "−"
                           : clue.operation == Operation::Multiplication   ? "×"
                           : clue.operation == Operation::Division         ? "÷"
                                                                           : "";
        text(fonts.bold, std::format("{}{}", clue.target, symbol), kLeft + first.y * cs + 7,
             kBoardY + first.x * cs + 5, cs * 0.2f, kMint);
    }

    for (int x = 0; x < n; ++x)
        for (int y = 0; y < n; ++y) {
            const int v = std::visit([&](const auto& s) { return s.displayValueAt(x, y); }, *app.active);
            if (v)
                textCentered(fonts.bold, std::to_string(v), {kLeft + y * cs, kBoardY + x * cs + cs * 0.08f, cs, cs},
                             cs * 0.44f, kNeon);
        }
}

void panel(App& app)
{
    const Rectangle r{kPanelX, kBoardY + 1, kPanelW, kBoard - 2};
    DrawRectangleRounded(r, 0.04f, 8, kPanel);
    DrawRectangleRoundedLinesEx(r, 0.04f, 8, 1, kGridLine);
    text(fonts.bold, "Recent solves", r.x + 19, r.y + 22, 19, kNeon);
    DrawLineEx({r.x + 19, r.y + 61}, {r.x + r.width - 19, r.y + 61}, 1, kGridLine);
    for (std::size_t i = 0; i < app.recent.size(); ++i) {
        const auto& row = app.recent[i];
        const float y = r.y + 80 + i * 41;
        const bool latest = i == 0 && !app.lastLoggedTime.empty() && row.puzzleId == app.id;
        if (latest)
            DrawRectangleRounded({r.x + 10, y - 9, r.width - 20, 36}, 0.2f, 6, kSelected);
        text(fonts.regular, row.puzzleId, r.x + 19, y, 15, kNeon);
        text(fonts.regular, ":", r.x + 143, y, 15, kDim);
        text(fonts.regular, row.time, r.x + r.width - 19 - textWidth(fonts.regular, row.time, 15), y, 15,
             latest ? kNeon : kMint);
    }
    DrawLineEx({r.x + 19, r.y + r.height - 62}, {r.x + r.width - 19, r.y + r.height - 62}, 1, kGridLine);
    text(fonts.bold, "Best", r.x + 19, r.y + r.height - 40, 16, kMint);
    const auto best = app.best ? formatTime(*app.best) : std::string("-");
    text(fonts.bold, best, r.x + r.width - 19 - textWidth(fonts.bold, best, 16), r.y + r.height - 40, 16, kNeon);
}

void footer(App& app)
{
    const Rectangle line{kLeft, 612, kContent, 40};
    const bool generating = app.generating();
    if (app.active && app.timer.finished() && GetTime() >= app.statusUntil) {
        const bool gaveUp = std::visit([](const auto& s) { return s.gaveUp(); }, *app.active);
        const auto msg = gaveUp ? "Solution revealed  ·  No score recorded"
                                : "Solved in " + formatTime(app.timer.elapsed());
        const float msgW = textWidth(fonts.bold, msg, 17), btnW = 170, gap = 16;
        const float x = kLeft + (kContent - msgW - gap - btnW) / 2;
        text(fonts.bold, msg, x, line.y + 11, 17, kNeon);
        const Rectangle next{x + msgW + gap, line.y, btnW, 40};
        DrawRectangleRounded(next, 0.2f, 6, hovered(next) ? kNeon : Color{30, 90, 45, 255});
        textCentered(fonts.bold, generating ? "Generating..." : "Next puzzle", next, 17,
                     hovered(next) ? kPage : kNeon);
        if (!app.dialog && !generating && clicked(next))
            app.request();
    } else {
        std::string msg;
        if (GetTime() < app.giveUpUntil)
            msg = "Press G again to give up and reveal the solution";
        else if (GetTime() < app.statusUntil)
            msg = app.status;
        else if (generating)
            msg = std::format("Generating a {} × {} {} puzzle...", app.size, app.size, difficultyName(app.level));
        else if (app.active)
            msg = std::format("1-{} to enter   ·   Arrows move   ·   Shift + arrows jump cages", app.boardSize());
        textCentered(fonts.regular, msg, line, 16, kMint);
    }

    if (!app.active)
        return;
    const char* shortcuts = app.timer.finished() ? "N New puzzle"
        : "Z Undo    Y Redo    Backspace Erase    R Reset    GG Give up    N New puzzle";
    textCentered(fonts.regular, shortcuts, {kLeft, 740, kContent, 24}, 13, kDim);
    const int n = app.boardSize();
    const float gap = 10, kw = (kContent - gap * (n - 1)) / n;
    const bool editable = !app.timer.finished() && !app.dialog;
    for (int d = 1; d <= n; ++d) {
        const Rectangle key{kLeft + (d - 1) * (kw + gap), 671, kw, 59};
        DrawRectangleRounded(key, 0.12f, 6, hovered(key) && editable ? kSelected : kKey);
        DrawRectangleRoundedLinesEx(key, 0.12f, 6, 1, kGridLine);
        textCentered(fonts.bold, std::to_string(d), key, 26, editable ? kNeon : kDim);
        if (editable && clicked(key))
            app.edit([&](auto& answers) { return answers.setValue(app.cursor.x, app.cursor.y, d); });
    }
}

void gameKeys(App& app)
{
    if (app.dialog || !IsWindowFocused() || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        app.giveUpUntil = 0;
    if (app.dialog)
        return;
    bool jump = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
    const auto handle = [&](int key) {
        if (key != KEY_G)
            app.giveUpUntil = 0;
        if (key == KEY_LEFT_SHIFT || key == KEY_RIGHT_SHIFT) {
            jump = true;
            return;
        }
        if (key == KEY_N && !app.generating()) {
            app.request();
            return;
        }
        if (!app.active || app.timer.finished())
            return;
        const auto move = [&](Direction direction) {
            app.cursor = app.navigation.move(app.cursor, direction, jump);
        };
        switch (key) {
        case KEY_UP: move(Direction::Up); break;
        case KEY_DOWN: move(Direction::Down); break;
        case KEY_LEFT: move(Direction::Left); break;
        case KEY_RIGHT: move(Direction::Right); break;
        case KEY_BACKSPACE:
        case KEY_DELETE:
            app.edit([&](auto& answers) { return answers.erase(app.cursor.x, app.cursor.y); });
            break;
        case KEY_G: app.confirmGiveUp(); break;
        case KEY_R: app.edit([](auto& answers) { return answers.reset(); }); break;
        case KEY_Z: app.edit([](auto& answers) { return answers.undo(); }); break;
        case KEY_Y: app.edit([](auto& answers) { return answers.redo(); }); break;
        default: {
            const int digit = key >= KEY_KP_0 ? key - KEY_KP_0 : key - KEY_ZERO;
            if (digit >= 1 && digit <= app.boardSize())
                app.edit([&](auto& answers) {
                    return answers.setValue(app.cursor.x, app.cursor.y, digit);
                });
        }
        }
    };
    // A quick tap can start and end between frames. Keep those presses in order.
    for (int key = GetKeyPressed(); key; key = GetKeyPressed())
        handle(key);
    for (int arrow : {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT})
        if (IsKeyPressedRepeat(arrow))
            handle(arrow);
}

void historyScreen(App& app)
{
    text(fonts.bold, "Solve history", kLeft, 132, 26, kNeon);
    text(fonts.regular, "Newest first", kLeft + kContent - textWidth(fonts.regular, "Newest first", 15), 140, 15, kDim);
    const float top = 179, rowH = 55, colSize = kLeft + 260, colLevel = kLeft + 372;
    DrawRectangleRec({kLeft, top, kContent, 48}, kRow);
    text(fonts.bold, "Puzzle ID", kLeft + 18, top + 15, 15, kMint);
    text(fonts.bold, "Size", colSize, top + 15, 15, kMint);
    text(fonts.bold, "Difficulty", colLevel, top + 15, 15, kMint);
    text(fonts.bold, "Time", kLeft + kContent - 18 - textWidth(fonts.bold, "Time", 15), top + 15, 15, kMint);

    if (app.history.empty()) {
        textCentered(fonts.regular, "No solves yet.", {kLeft, top + 48, kContent, 80}, 16, kDim);
        return;
    }
    const float viewTop = top + 48, viewH = kHeight - viewTop - 24;
    const float maxScroll = std::max(0.0f, app.history.size() * rowH - viewH);
    if (!app.dialog)
        app.scroll = std::clamp(app.scroll - GetMouseWheelMove() * 40, 0.0f, maxScroll);

    BeginScissorMode(static_cast<int>(kLeft), static_cast<int>(viewTop), static_cast<int>(kContent),
                     static_cast<int>(viewH));
    for (std::size_t i = 0; i < app.history.size(); ++i) {
        const auto& row = app.history[i];
        const float y = viewTop + i * rowH - app.scroll;
        if (y + rowH < viewTop || y > viewTop + viewH)
            continue;
        DrawRectangleRec({kLeft, y, kContent, rowH}, kCell);
        DrawLineEx({kLeft, y + rowH}, {kLeft + kContent, y + rowH}, 1, kGridLine);
        text(fonts.bold, row.puzzleId, kLeft + 18, y + 18, 17, kNeon);
        const float iconX = kLeft + 18 + textWidth(fonts.bold, row.puzzleId, 17) + 14;
        copyIcon(iconX, y + 19, kDim);
        if (!app.dialog && clicked({iconX - 4, y + 12, 24, 30}) && GetMousePosition().y >= viewTop) {
            SetClipboardText(row.puzzleId.c_str());
            app.flash("Copied " + row.puzzleId);
        }
        text(fonts.regular, std::format("{} × {}", row.size, row.size), colSize, y + 18, 16, kMint);
        text(fonts.regular, row.difficulty, colLevel, y + 18, 16, kMint);
        text(fonts.regular, row.time, kLeft + kContent - 18 - textWidth(fonts.regular, row.time, 17), y + 18, 17,
             kMint);
    }
    EndScissorMode();
    if (GetTime() < app.statusUntil)
        textCentered(fonts.regular, app.status, {kLeft, kHeight - 24, kContent, 20}, 14, kMint);
}

void dialog(App& app)
{
    DrawRectangle(0, 0, kWidth, kHeight, {0, 0, 0, 190});
    const Rectangle box{kLeft + 139, 244, 437, 292};
    DrawRectangleRounded(box, 0.06f, 8, kPanel);
    DrawRectangleRoundedLinesEx(box, 0.06f, 8, 1.5f, Color{60, 140, 80, 255});
    clipboardIcon(box.x + 32, box.y + 33, kNeon);
    text(fonts.bold, "Play by ID", box.x + 66, box.y + 30, 24, kNeon);
    const Rectangle close{box.x + box.width - 50, box.y + 26, 28, 28};
    DrawLineEx({close.x + 7, close.y + 7}, {close.x + 21, close.y + 21}, 2, kMint);
    DrawLineEx({close.x + 21, close.y + 7}, {close.x + 7, close.y + 21}, 2, kMint);
    text(fonts.regular, "Enter a puzzle ID saved on this device.", box.x + 28, box.y + 75, 15, kMint);

    const Rectangle field{box.x + 28, box.y + 112, box.width - 56, 50};
    DrawRectangleRounded(field, 0.15f, 6, kPage);
    DrawRectangleRoundedLinesEx(field, 0.15f, 6, 2, kNeon);
    const bool caret = static_cast<int>(GetTime() * 2) % 2 == 0;
    text(fonts.regular, app.input + (caret ? "_" : ""), field.x + 18, field.y + 14, 21, kNeon);
    const Rectangle paste{field.x + field.width - 40, field.y + 10, 30, 30};
    clipboardIcon(paste.x + 8, paste.y + 5, kNeon);

    // Typing and the standard paste shortcut both work. The icon is the only clipboard read.
    for (int c = GetCharPressed(); c; c = GetCharPressed())
        if (c >= 32 && c < 127 && app.input.size() < 32)
            app.input += static_cast<char>(c);
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !app.input.empty())
        app.input.pop_back();
    const bool modifier = IsKeyDown(KEY_LEFT_SUPER) || IsKeyDown(KEY_RIGHT_SUPER) ||
                          IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if ((modifier && IsKeyPressed(KEY_V)) || clicked(paste))
        if (const char* clip = GetClipboardText())
            app.input = std::string(clip).substr(0, 32);
    app.lookUp();

    if (app.match) {
        const auto info = std::visit([](const auto& s) {
            return std::format("{} × {} · {}", s.size(), s.size(), difficultyName(s.getDifficulty()));
        }, *app.match);
        DrawCircleLines(static_cast<int>(box.x + 38), static_cast<int>(box.y + 186), 9, kNeon);
        DrawLineEx({box.x + 34, box.y + 186}, {box.x + 37, box.y + 189}, 1.5f, kNeon);
        DrawLineEx({box.x + 37, box.y + 189}, {box.x + 43, box.y + 182}, 1.5f, kNeon);
        text(fonts.bold, info, box.x + 58, box.y + 177, 17, kNeon);
    } else if (!app.dialogError.empty()) {
        text(fonts.regular, app.dialogError, box.x + 28, box.y + 178, 14, kError);
    }

    const Rectangle play{box.x + 28, box.y + 218, box.width - 56, 46};
    DrawRectangleRounded(play, 0.15f, 6, app.match ? kNeon : kKey);
    textCentered(fonts.bold, "Play puzzle", play, 18, app.match ? kPage : kDim);

    if (app.match && (clicked(play) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)))
        app.playMatch();
    else if (clicked(close) || IsKeyPressed(KEY_ESCAPE))
        app.dialog = false;
}

int main(int argc, char** argv)
{
    // --screenshot <png> saves the first playable frame and exits (for docs and smoke tests).
    const char* screenshot = argc == 3 && std::strcmp(argv[1], "--screenshot") == 0 ? argv[2] : nullptr;

    bool terminal = argc == 2 && std::strcmp(argv[1], "--terminal") == 0;
    if (argc != 1 && !terminal && !screenshot) {
        std::cerr << "Usage: main [--terminal | --screenshot file.png]\n";
        return 1;
    }
#if defined(__linux__)
    const char* display = std::getenv("DISPLAY");
    if (!screenshot && (!display || !*display))
        terminal = true;
#endif
    if (terminal) {
        try {
            return runTerminal(std::cin, std::cout);
        } catch (const std::exception& e) {
            std::cerr << "kenken: " << e.what() << '\n';
            return 1;
        }
    }

#ifdef _WIN32
    // Double-clicking bin/KenKen.exe should use the same history as running from the root.
    if (!screenshot) {
        const auto root = std::filesystem::path(GetApplicationDirectory()) / "..";
        if (std::filesystem::exists(root / "play/assets"))
            std::filesystem::current_path(root);
    }
#endif
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(kWidth, kHeight, "kenken");
    if (!IsWindowReady())
        return 1;
    SetExitKey(KEY_NULL); // Escape closes dialogs, not the game
    SetTargetFPS(60);
    fonts = {loadFont("AzeretMono-500.ttf"), loadFont("AzeretMono-800.ttf")};

    int status = 0;
    try {
        App app;
        app.request();
        int readyFrames = 0;
        while (!WindowShouldClose()) {
            app.poll();
            if (app.showHistory && !app.dialog && IsKeyPressed(KEY_ESCAPE))
                app.showHistory = false;
            if (!app.showHistory)
                gameKeys(app);

            BeginDrawing();
            ClearBackground(kPage);
            header(app);
            if (app.showHistory) {
                historyScreen(app);
            } else {
                controls(app);
                board(app);
                panel(app);
                footer(app);
            }
            if (app.dialog)
                dialog(app);
            EndDrawing();

            if (screenshot && !app.active && !app.generating()) {
                std::cerr << app.status << '\n';
                status = 1;
                break;
            }
            if (screenshot && app.active && ++readyFrames == 3) {
                Image image = LoadImageFromScreen();
#ifdef _WIN32
                // raylib 5.5 reads the scaled desktop size even for a fixed-size framebuffer.
                if (image.width > kWidth && image.height > kHeight)
                    ImageCrop(&image, {0, static_cast<float>(image.height - kHeight), kWidth, kHeight});
#endif
                if (!ExportImage(image, screenshot))
                    status = 1;
                UnloadImage(image);
                break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "kenken: " << e.what() << '\n';
        status = 1;
    }

    UnloadFont(fonts.regular);
    UnloadFont(fonts.bold);
    CloseWindow();
    return status;
}
