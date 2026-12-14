#pragma once

#include <cxxtest/TestSuite.h>
#include "../generator/GeneratorEasy.hpp"
#include "../generator/GeneratorMedium.hpp"
#include "../generator/GeneratorDifficult.hpp"
#include "GridFixture.hpp"

class GeneratorTest : public CxxTest::TestSuite {
    template <PuzzleSize S>
    void checkLayout(const Grid<S>& grid, int maxSize, int minPercent, int maxPercent,
                     Operation lastOperation)
    {
        int singles = 0;
        bool vertical = false;
        bool horizontal = false;
        std::array<bool, 5> operations{};
        for (const auto& cage : grid.cages()) {
            const auto& cells = cage.getCells();
            TS_ASSERT(static_cast<int>(cells.size()) <= maxSize);
            singles += cells.size() == 1;
            operations[static_cast<int>(cage.getOperation())] = true;
            for (const auto& cell : cells) {
                vertical |= cell.loc.x != cells.front().loc.x;
                horizontal |= cell.loc.y != cells.front().loc.y;
            }
        }
        TS_ASSERT(vertical && horizontal);
        const int count = static_cast<int>(grid.cages().size());
        TS_ASSERT(minPercent * count <= 100 * singles && 100 * singles <= maxPercent * count);
        for (int i = 1; i <= static_cast<int>(Operation::Division); ++i)
            TS_ASSERT_EQUALS(operations[i], i <= static_cast<int>(lastOperation));

        // At least one row must differ from every rotation of the first.
        constexpr int N = static_cast<int>(S);
        bool nonCyclic = false;
        for (int row = 1; row < N; ++row) {
            bool rotation = false;
            for (int offset = 0; offset < N; ++offset) {
                bool matches = true;
                for (int col = 0; col < N; ++col)
                    matches &= grid.valueAt(row, col) == grid.valueAt(0, (col + offset) % N);
                rotation |= matches;
            }
            nonCyclic |= !rotation;
        }
        TS_ASSERT(nonCyclic);
    }

    template <PuzzleSize S> void checkGenerators()
    {
        GeneratorEasy<S> easy;
        GeneratorMedium<S> medium;
        GeneratorDifficult<S> difficult;
        const iGenerator<S>* generators[] = {&easy, &medium, &difficult};
        const Difficulty levels[] = {Difficulty::Easy, Difficulty::Medium, Difficulty::Difficult};
        std::mt19937 rng(42);
        for (int i = 0; i < 3; ++i) {
            const auto puzzle = generators[i]->generate(rng);
            TS_ASSERT(puzzle.getDifficulty() == levels[i]);
            TS_ASSERT_EQUALS(puzzle.size(), static_cast<std::size_t>(S));
            TS_ASSERT_THROWS_NOTHING(generators[i]->validate(puzzle.grid().cages()));
            switch (levels[i]) {
            case Difficulty::Easy:
                checkLayout(puzzle.grid(), 2, 20, 35, Operation::Subtraction);
                break;
            case Difficulty::Medium:
                checkLayout(puzzle.grid(), 3, 5, 15, Operation::Multiplication);
                break;
            case Difficulty::Difficult:
                checkLayout(puzzle.grid(), 5, 0, 5, Operation::Division);
                break;
            }
        }
    }

public:
    void testRuntimeDispatch()
    {
        checkGenerators<PuzzleSize::x4>();
        checkGenerators<PuzzleSize::x5>();
        checkGenerators<PuzzleSize::x6>();
    }

    void testValidationThroughInterface()
    {
        GeneratorEasy<PuzzleSize::x4> easy;
        const iGenerator<PuzzleSize::x4>& generator = easy;
        auto cages = test::GridFixture<PuzzleSize::x4>().cages;
        cages.front() = Cage({{{0, 0}, 1}}, 2, Operation::None);
        TS_ASSERT_THROWS(generator.validate(cages), const kenken::error::InvalidSingleCell&);
        cages.pop_back();
        TS_ASSERT_THROWS(generator.validate(cages), const kenken::error::IncompleteGrid&);
    }
};
