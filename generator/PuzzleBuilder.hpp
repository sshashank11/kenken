#pragma once

#include <algorithm>
#include <array>
#include <numeric>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "../model/Cage.hpp"
#include "../model/PuzzleSize.hpp"

struct GeneratorRules {
    int maxCageSize;
    int minSinglePercent;
    int maxSinglePercent;
    std::vector<Operation> operations;
};

template <PuzzleSize S> class PuzzleBuilder {
    static constexpr int N = static_cast<int>(S);
    using Board = std::array<int, N * N>;

    std::mt19937& rng;
    const GeneratorRules rules;
    Board board{};
    std::array<unsigned, N> rows{}, columns{};

    // Backtrack if every row is a rotation of the first row.
    bool cyclic() const
    {
        for (int row = 1; row < N; ++row) {
            const auto first = board.begin();
            const auto start = first + row * N;
            const auto shift = std::find(first, first + N, *start) - first;
            for (int col = 1; col < N; ++col) {
                if (start[col] != board[(shift + col) % N])
                    return false;
            }
        }
        return true;
    }

    bool fill(int index)
    {
        if (index == N * N)
            return !cyclic();

        const int row = index / N;
        const int col = index % N;
        std::array<int, N> digits;
        std::iota(digits.begin(), digits.end(), 1);
        std::shuffle(digits.begin(), digits.end(), rng);
        for (int digit : digits) {
            const unsigned bit = 1u << digit;
            if ((rows[row] | columns[col]) & bit)
                continue;
            board[index] = digit;
            rows[row] |= bit;
            columns[col] |= bit;
            if (fill(index + 1))
                return true;
            rows[row] ^= bit;
            columns[col] ^= bit;
        }
        return false;
    }

    int pick(int count)
    {
        return std::uniform_int_distribution<int>(0, count - 1)(rng);
    }

    // Grow from any exposed edge, allowing vertical runs and bent cages.
    std::vector<Cell> grow(int start, std::array<bool, N * N>& used)
    {
        const int desired = 2 + pick(rules.maxCageSize - 1);
        std::vector<Cell> cells;
        std::vector<int> frontier{start};
        while (!frontier.empty() && static_cast<int>(cells.size()) < desired) {
            const int index = frontier[pick(static_cast<int>(frontier.size()))];
            std::erase(frontier, index);
            used[index] = true;
            const int x = index / N;
            const int y = index % N;
            cells.push_back({{x, y}, board[index]});
            for (auto [a, b] : {CellRaw{x - 1, y}, CellRaw{x + 1, y},
                                CellRaw{x, y - 1}, CellRaw{x, y + 1}}) {
                if (a >= 0 && a < N && b >= 0 && b < N && !used[a * N + b])
                    frontier.push_back(a * N + b);
            }
        }
        return cells;
    }

    Cage makeCage(std::vector<Cell> cells)
    {
        if (cells.size() == 1) {
            const int target = cells.front().value;
            return Cage(std::move(cells), target, Operation::None);
        }

        auto operations = rules.operations;
        const auto [low, high] = std::minmax(cells[0].value, cells[1].value);
        if (cells.size() != 2)
            std::erase(operations, Operation::Subtraction);
        if (cells.size() != 2 || high % low != 0)
            std::erase(operations, Operation::Division);

        if (operations.empty())
            throw std::invalid_argument("No operation available for this cage");
        const auto op = operations[pick(static_cast<int>(operations.size()))];
        int target = 0;
        switch (op) {
        case Operation::Addition:
            for (const Cell& cell : cells)
                target += cell.value;
            break;
        case Operation::Multiplication:
            target = 1;
            for (const Cell& cell : cells)
                target *= cell.value;
            break;
        case Operation::Subtraction:
            target = high - low;
            break;
        case Operation::Division:
            target = high / low;
            break;
        case Operation::None:
            throw std::logic_error("A multi-cell cage requires an operation");
        }
        return Cage(std::move(cells), target, op);
    }

public:
    PuzzleBuilder(std::mt19937& random, GeneratorRules settings)
        : rng(random)
        , rules(std::move(settings))
    {
        if (rules.maxCageSize < 2 || rules.maxCageSize > 5)
            throw std::invalid_argument("Maximum cage size must be between 2 and 5");
        if (!fill(0))
            throw std::runtime_error("Could not construct a Latin square");
    }

    // An empty result means this partition missed the selected difficulty.
    std::vector<Cage> tryLayout()
    {
        std::array<bool, N * N> used{};
        Board order;
        std::iota(order.begin(), order.end(), 0);
        std::shuffle(order.begin(), order.end(), rng);

        std::vector<Cage> cages;
        int singles = 0;
        bool vertical = false;
        bool horizontal = false;
        for (int index : order) {
            if (used[index])
                continue;
            auto cells = grow(index, used);
            if (cells.size() == 1)
                ++singles;
            for (const auto& cell : cells) {
                vertical |= cell.loc.x != cells.front().loc.x;
                horizontal |= cell.loc.y != cells.front().loc.y;
            }
            cages.push_back(makeCage(std::move(cells)));
        }

        const int count = static_cast<int>(cages.size());
        if (!vertical || !horizontal || singles * 100 < rules.minSinglePercent * count ||
            singles * 100 > rules.maxSinglePercent * count)
            return {};
        // Each level should actually use its additional operations.
        for (auto op : rules.operations) {
            if (std::ranges::find(cages, op, &Cage::getOperation) == cages.end())
                return {};
        }
        return cages;
    }
};
