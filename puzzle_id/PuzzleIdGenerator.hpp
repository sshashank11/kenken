#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../model/Puzzle.hpp"
#include "Sha256.hpp"

namespace kenken::play {
class PuzzleCache;
}

// Keep one generator per collection. Each issued ID belongs to exactly one puzzle
// for the lifetime of this generator, even if two puzzles share a short hash.
class PuzzleIdGenerator {
public:
    template <PuzzleSize S> std::string generate(const Puzzle<S>& puzzle)
    {
        return assign(encode(puzzle), [this](const std::string& id, std::string& key) {
            // try_emplace leaves key intact if the ID is already taken.
            const auto [entry, inserted] = issued_.try_emplace(id, std::move(key));
            return inserted || entry->second == key;
        });
    }

private:
    friend class kenken::play::PuzzleCache;

    // Both storage backends accept a free ID or an exact repeat, and skip collisions.
    static std::string assign(std::string key, auto tryClaim)
    {
        const auto digest = kenken::detail::sha256(key);
        const auto hash = (std::uint64_t{digest[0]} << 32) | digest[1];
        const auto start = hash % capacity;
        auto id = key.substr(0, 2);
        id.resize(2 + suffixLength);
        auto candidate = start;
        do {
            auto value = candidate;
            for (auto i = id.size(); i > 2; --i) {
                id[i - 1] = alphabet[value % alphabet.size()];
                value /= alphabet.size();
            }

            if (tryClaim(id, key))
                return id;
            candidate = (candidate + 1) % capacity;
        } while (candidate != start);
        throw std::overflow_error("No puzzle IDs left for this board size");
    }

    static constexpr std::string_view alphabet =
        "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    static constexpr std::size_t suffixLength = 8;
    static constexpr std::uint64_t capacity = [] {
        std::uint64_t count = 1;
        for (std::size_t i = 0; i < suffixLength; ++i)
            count *= alphabet.size();
        return count;
    }();

    std::unordered_map<std::string, std::string> issued_;

    static char symbol(Operation op)
    {
        switch (op) {
        case Operation::None:
            return '=';
        case Operation::Addition:
            return '+';
        case Operation::Subtraction:
            return '-';
        case Operation::Multiplication:
            return '*';
        case Operation::Division:
            return '/';
        }
        throw std::invalid_argument("Unknown cage operation");
    }

    // Size and row-major answer, then clues such as |01+5 and |A=3.
    // Each cell index fits in one base-62 digit on all supported boards.
    template <PuzzleSize S> static std::string encode(const Puzzle<S>& puzzle)
    {
        static_assert(S == PuzzleSize::x4 || S == PuzzleSize::x5 || S == PuzzleSize::x6);
        const auto& grid = puzzle.grid();
        const auto n = puzzle.size();
        std::string key = "x" + std::to_string(n);
        for (std::size_t row = 0; row < n; ++row)
            for (std::size_t col = 0; col < n; ++col)
                key += alphabet.at(grid.valueAt(row, col));

        // Cage order and the order of cells within each cage are incidental.
        std::vector<std::string> clues;
        clues.reserve(grid.cages().size());
        for (const auto& cage : grid.cages()) {
            std::string clue;
            for (const auto& cell : cage.getCells())
                clue += alphabet.at(cell.loc.x * n + cell.loc.y);
            std::ranges::sort(clue);
            clue += symbol(cage.getOperation());
            clue += std::to_string(cage.getTarget());
            clues.push_back(std::move(clue));
        }
        std::ranges::sort(clues);
        for (const auto& clue : clues) {
            key += '|';
            key += clue;
        }
        return key;
    }
};
