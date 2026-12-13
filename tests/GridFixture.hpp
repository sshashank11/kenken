#pragma once

#include <array>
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

} // namespace test
