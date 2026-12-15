#include "Terminal.hpp"

#include <format>
#include <iostream>
#include <sstream>
#include <string>

#include "AttemptTimer.hpp"
#include "BoardNavigation.hpp"
#include "GenerationPool.hpp"
#include "PuzzleCache.hpp"
#include "PuzzleLogger.hpp"

namespace kenken::play {
namespace {

char symbol(Operation op)
{
    switch (op) {
    case Operation::Addition: return '+';
    case Operation::Subtraction: return '-';
    case Operation::Multiplication: return '*';
    case Operation::Division: return '/';
    case Operation::None: return ' ';
    }
    throw std::invalid_argument("Unknown operation");
}

template <PuzzleSize S>
void printBoard(const Session<S>& game, const BoardNavigation& nav, std::ostream& out)
{
    const int n = static_cast<int>(game.size());
    out << "   ";
    for (int col = 1; col <= n; ++col)
        out << "   " << col << " ";
    out << '\n';
    for (int row = 0; row < n; ++row) {
        out << " " << row + 1 << " ";
        for (int col = 0; col < n; ++col) {
            const int value = game.displayValueAt(row, col);
            const char label = static_cast<char>('A' + nav.cageAt({row, col}));
            out << " " << label << ":" << (value ? static_cast<char>('0' + value) : '.') << " ";
        }
        out << '\n';
    }
    out << "Cages (matching letters share a clue)\n";
    int index = 0;
    for (const auto& clue : game.clues()) {
        out << std::format("{}={:<7}", static_cast<char>('A' + index),
                           std::to_string(clue.target) + symbol(clue.operation));
        if (++index % 4 == 0)
            out << '\n';
    }
    out << '\n';
}

} // namespace

int runTerminal(std::istream& input, std::ostream& output)
{
    PuzzleCache cache("data/puzzles");
    PuzzleLogger log("data/puzzle_log.db");
    GenerationPool pool(1, 1);
    auto game = pool.submit<PuzzleSize::x4>(Difficulty::Easy).get();
    const auto id = cache.store(game);
    const BoardNavigation nav(4, game.clues());
    auto& answers = game.answers();
    AttemptTimer timer;
    output << "KenKen   4 x 4   Easy   " << id << "\n"
           << "Use 1-4 once per row and column. Meet each cage's arithmetic clue.\n"
           << "Enter row column digit (0 clears), z to undo, y to redo, r to reset.\n"
           << "Enter gg to give up and reveal the solution, or q to quit.\n";
    bool confirming = false;
    timer.start();
    for (;;) {
        printBoard(game, nav, output);
        if (game.isSolved()) {
            timer.finish();
            log.log(id, game.size(), game.getDifficulty(), timer.elapsed());
            output << "Solved in " << formatTime(timer.elapsed()) << '\n';
            return 0;
        }
        output << "> " << std::flush;
        std::string line;
        if (!std::getline(input, line) || line == "q" || line == "quit")
            return 0;
        const bool singleG = line == "g" || line == "G";
        if ((singleG && confirming) || (line.size() == 2 && line.find_first_not_of("gG") == std::string::npos)) {
            game.giveUp();
            timer.finish();
            output << "Solution revealed. No score recorded.\n";
            printBoard(game, nav, output);
            return 0;
        }
        confirming = singleG;
        if (confirming) {
            output << "Enter g again to give up and reveal the solution.\n";
            continue;
        }
        if (line.size() == 1 && line.find_first_of("zZyYrR") != std::string::npos) {
            if (!answers.handleKey(line.front()))
                output << "No edit available.\n";
            continue;
        }
        std::istringstream command(line);
        int row, col, value;
        std::string extra;
        if (!(command >> row >> col >> value) || command >> extra ||
            row < 1 || row > 4 || col < 1 || col > 4 || value < 0 || value > 4) {
            output << "Use row column digit, for example 1 2 3.\n";
            continue;
        }
        if (value == 0)
            answers.erase(row - 1, col - 1);
        else
            answers.setValue(row - 1, col - 1, value);
    }
}

} // namespace kenken::play
