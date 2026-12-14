#pragma once

#include <array>
#include <cstdlib>
#include <string_view>
#include <utility>
#include "../model/Puzzle.hpp"

namespace test {

inline Cage singleCell(int x, int y, int value)
{
    return Cage({{{x, y}, value}}, value, Operation::None);
}

template <PuzzleSize S> struct GridFixture {
    static constexpr int N = static_cast<int>(S);
    std::array<std::array<int, N>, N> solution{};
    std::vector<Cage> cages;

    GridFixture()
    {
        // A non-symmetric Latin square makes transposed coordinates detectable.
        for (int x = 0; x < N; ++x) {
            for (int y = 0; y < N; ++y) {
                solution[x][y] = (x + N - y) % N + 1;
                cages.push_back(singleCell(x, y, solution[x][y]));
            }
        }
    }
};

inline Puzzle<PuzzleSize::x6> pairedPuzzle(std::string_view clues)
{
    // One symbol per consecutive horizontal pair. '=' leaves the two givens separate.
    const test::GridFixture<PuzzleSize::x6> fixture;
    std::vector<Cage> cages;
    for (std::size_t i = 0; i < clues.size(); ++i) {
        const auto& left = fixture.cages[2 * i];
        const auto& right = fixture.cages[2 * i + 1];
        const Cell a = left.getCells().front(), b = right.getCells().front();
        const std::vector<Cell> pair{a, b};
        switch (clues[i]) {
        case '=':
            cages.push_back(left);
            cages.push_back(right);
            break;
        case '+':
            cages.emplace_back(pair, a.value + b.value, Operation::Addition);
            break;
        case '-':
            cages.emplace_back(pair, std::abs(a.value - b.value), Operation::Subtraction);
            break;
        case '*':
            cages.emplace_back(pair, a.value * b.value, Operation::Multiplication);
            break;
        }
    }
    return Puzzle<PuzzleSize::x6>(std::move(cages), Difficulty::Easy);
}

// Both canonical encodings hash to x6KuzMz6pY before probing.
inline auto collidingPuzzles()
{
    return std::pair{pairedPuzzle("======+=+=+=**-++-"), pairedPuzzle("======-++=--++--=*")};
}

} // namespace test
