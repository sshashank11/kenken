#pragma once

#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"

class GridComparisonTest : public CxxTest::TestSuite {
    template <PuzzleSize S> void checkEveryCell()
    {
        const test::GridFixture<S> fixture;
        const Grid<S> grid(fixture.cages);
        auto reference = fixture.solution;
        TS_ASSERT(grid == reference);
        TS_ASSERT(grid.mismatchedCells(reference).empty());

        for (int x = 0; x < fixture.N; ++x) {
            for (int y = 0; y < fixture.N; ++y) {
                reference[x][y] = reference[x][y] % fixture.N + 1;
                TS_ASSERT(grid != reference);
                const std::vector<CellRaw> expected{{x, y}};
                TS_ASSERT(grid.mismatchedCells(reference) == expected);
                reference[x][y] = fixture.solution[x][y];
            }
        }
        TS_ASSERT(grid == reference);
        TS_ASSERT(grid.mismatchedCells(reference).empty());
    }

public:
    void testFourByFour() { checkEveryCell<PuzzleSize::x4>(); }
    void testFiveByFive() { checkEveryCell<PuzzleSize::x5>(); }
    void testSixBySix() { checkEveryCell<PuzzleSize::x6>(); }

    void testMultipleMismatchesInCoordinateOrder()
    {
        const test::GridFixture<PuzzleSize::x4> fixture;
        const Grid<PuzzleSize::x4> grid(fixture.cages);
        auto reference = fixture.solution;
        reference[3][0] = 1;
        reference[0][2] = 0;
        reference[0][1] = 2;
        const std::vector<CellRaw> expected{{0, 1}, {0, 2}, {3, 0}};
        TS_ASSERT(grid != reference);
        TS_ASSERT(grid.mismatchedCells(reference) == expected);
    }

    void testBlankGridReportsEveryCell()
    {
        const test::GridFixture<PuzzleSize::x4> fixture;
        const Grid<PuzzleSize::x4> grid(fixture.cages);
        std::array<std::array<int, 4>, 4> blank{};
        std::vector<CellRaw> expected;
        for (int x = 0; x < 4; ++x)
            for (int y = 0; y < 4; ++y)
                expected.push_back({x, y});
        TS_ASSERT(grid != blank);
        TS_ASSERT(grid.mismatchedCells(blank) == expected);
    }
};
