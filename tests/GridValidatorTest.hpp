#pragma once

#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"
#include "../validation/GridValidator.hpp"

class GridValidatorTest : public CxxTest::TestSuite {
    GridValidator<PuzzleSize::x4> validator;
    const test::GridFixture<PuzzleSize::x4> valid;

public:
    void testValidGrids()
    {
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(valid.cages));
        TS_ASSERT_THROWS_NOTHING(GridValidator<PuzzleSize::x5>().validateDefinition(
            test::GridFixture<PuzzleSize::x5>().cages));
        TS_ASSERT_THROWS_NOTHING(GridValidator<PuzzleSize::x6>().validateDefinition(
            test::GridFixture<PuzzleSize::x6>().cages));
    }

    void testCoordinatesOutsideEachEdge()
    {
        auto cages = valid.cages;
        for (auto loc : {CellRaw{-1, 0}, CellRaw{0, -1}, CellRaw{4, 0}, CellRaw{0, 4}}) {
            cages.front() = test::singleCell(loc.x, loc.y, 1);
            TS_ASSERT_THROWS(validator.validateDefinition(cages),
                             const kenken::error::CoordinateOutOfBounds&);
        }
    }

    void testOverlappingCages()
    {
        auto cages = valid.cages;
        cages.push_back(test::singleCell(0, 0, 1));
        TS_ASSERT_THROWS(validator.validateDefinition(cages),
                         const kenken::error::DuplicateGridCell&);
    }

    void testMissingCell()
    {
        auto cages = valid.cages;
        cages.pop_back();
        TS_ASSERT_THROWS(validator.validateDefinition(cages),
                         const kenken::error::IncompleteGrid&);
    }

    void testValuesOutsideRange()
    {
        auto cages = valid.cages;
        for (int value : {-1, 0, 5}) {
            cages.front() = test::singleCell(0, 0, value);
            TS_ASSERT_THROWS(validator.validateDefinition(cages),
                             const kenken::error::CellValueOutOfRange&);
        }
    }

    void testDuplicateInRowOnly()
    {
        auto cages = valid.cages;
        // Swap values within one column to preserve column uniqueness.
        cages[0] = test::singleCell(0, 0, valid.solution[1][0]);
        cages[4] = test::singleCell(1, 0, valid.solution[0][0]);
        TS_ASSERT_THROWS(validator.validateDefinition(cages),
                         const kenken::error::DuplicateRowValue&);
    }

    void testDuplicateInColumnOnly()
    {
        auto cages = valid.cages;
        cages[0] = test::singleCell(0, 0, valid.solution[0][1]);
        cages[1] = test::singleCell(0, 1, valid.solution[0][0]);
        TS_ASSERT_THROWS(validator.validateDefinition(cages),
                         const kenken::error::DuplicateColumnValue&);
    }
};
