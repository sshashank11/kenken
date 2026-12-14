#pragma once

#include <algorithm>
#include <array>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

#include "../model/Puzzle.hpp"
#include "../validation/CageValidator.hpp"
#include "../validation/GridValidator.hpp"

template <PuzzleSize S> class iGenerator {
public:
    virtual ~iGenerator() = default;
    virtual Difficulty getDifficulty() const = 0;

    void validate(const std::vector<Cage>& cages) const
    {
        GridValidator<S>{}.validateDefinition(cages);
        CageValidator validator;
        for (const auto& cage : cages) {
            validator.validateDefinition(cage.getCells(), cage.getOperation(), cage.getTarget());
        }
    }

    Puzzle<S> generate() const
    {
        auto cages = buildCages();
        validate(cages);
        return Puzzle<S>(std::move(cages), getDifficulty());
    }

protected:
    virtual std::vector<Cage> buildCages() const = 0;

    // Walk a randomized Latin square in alternating directions so cages
    // that cross a row boundary stay connected.
    static std::vector<Cage> buildSumCages(int maxSize)
    {
        constexpr int N = static_cast<int>(S);
        std::mt19937 rng(std::random_device{}());
        std::array<int, N> digits;
        std::iota(digits.begin(), digits.end(), 1);
        std::shuffle(digits.begin(), digits.end(), rng);

        std::uniform_int_distribution<int> cageSize(maxSize - 1, maxSize);
        std::vector<Cage> cages;
        for (int index = 0; index < N * N;) {
            // Leave a short first cage when the maximum spans an entire row.
            const int desired = index == 0 ? std::min(maxSize, N - 1) : cageSize(rng);
            const int length = std::min(desired, N * N - index);
            std::vector<Cell> cells;
            int target = 0;
            for (int i = 0; i < length; ++i, ++index) {
                const int x = index / N;
                const int y = x % 2 == 0 ? index % N : N - 1 - index % N;
                const int value = digits[(x + y) % N];
                cells.push_back({{x, y}, value});
                target += value;
            }
            cages.emplace_back(std::move(cells), target,
                               length == 1 ? Operation::None : Operation::Addition);
        }
        return cages;
    }
};
