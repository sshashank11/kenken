#pragma once

#include <cxxtest/TestSuite.h>
#include "../validation/CageValidator.hpp"

class CageValidatorTest : public CxxTest::TestSuite {
    CageValidator validator;
    const std::vector<Cell> single{{{0, 0}, 2}};
    const std::vector<Cell> pair{{{0, 0}, 2}, {{0, 1}, 4}};
    const std::vector<Cell> corner{{{0, 0}, 2}, {{0, 1}, 4}, {{1, 1}, 3}};

public:
    void testValidOperations()
    {
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(single, Operation::None, 2));
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(corner, Operation::Addition, 9));
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(corner, Operation::Multiplication, 24));
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(pair, Operation::Subtraction, 2));
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(pair, Operation::Division, 2));
    }

    void testEmptyCage()
    {
        TS_ASSERT_THROWS(validator.validateDefinition({}, Operation::Addition, 3),
                         const kenken::error::EmptyCage&);
    }

    void testDuplicateLocationAndReuseAfterFailure()
    {
        const std::vector<Cell> duplicate{{{0, 0}, 2}, {{0, 0}, 4}};
        TS_ASSERT_THROWS(validator.validateDefinition(duplicate, Operation::Addition, 6),
                         const kenken::error::DuplicateCell&);
        TS_ASSERT_THROWS_NOTHING(validator.validateDefinition(pair, Operation::Addition, 6));
    }

    void testDiagonalCellsAreDisconnected()
    {
        const std::vector<Cell> diagonal{{{0, 0}, 2}, {{1, 1}, 4}};
        TS_ASSERT_THROWS(validator.validateDefinition(diagonal, Operation::Addition, 6),
                         const kenken::error::DisconnectedCage&);
    }

    void testInvalidSizes()
    {
        TS_ASSERT_THROWS(validator.validateDefinition(pair, Operation::None, 2),
                         const kenken::error::InvalidCageSize&);
        for (auto op : {Operation::Addition, Operation::Multiplication,
                        Operation::Subtraction, Operation::Division}) {
            TS_ASSERT_THROWS(validator.validateDefinition(single, op, 2),
                             const kenken::error::InvalidCageSize&);
        }
        for (auto op : {Operation::Subtraction, Operation::Division}) {
            TS_ASSERT_THROWS(validator.validateDefinition(corner, op, 2),
                             const kenken::error::InvalidCageSize&);
        }
    }

    void testWrongTargets()
    {
        TS_ASSERT_THROWS(validator.validateDefinition(single, Operation::None, 1),
                         const kenken::error::InvalidSingleCell&);
        TS_ASSERT_THROWS(validator.validateDefinition(pair, Operation::Addition, 7),
                         const kenken::error::InvalidSum&);
        TS_ASSERT_THROWS(validator.validateDefinition(pair, Operation::Subtraction, 3),
                         const kenken::error::InvalidDifference&);
        TS_ASSERT_THROWS(validator.validateDefinition(pair, Operation::Multiplication, 6),
                         const kenken::error::InvalidProduct&);
        TS_ASSERT_THROWS(validator.validateDefinition(pair, Operation::Division, 3),
                         const kenken::error::InvalidQuotient&);
    }

    void testDivisionRequiresExactQuotient()
    {
        const std::vector<Cell> remainder{{{0, 0}, 5}, {{0, 1}, 2}};
        TS_ASSERT_THROWS(validator.validateDefinition(remainder, Operation::Division, 2),
                         const kenken::error::InvalidQuotient&);
    }

    void testDivisionByZero()
    {
        const std::vector<Cell> zero{{{0, 0}, 4}, {{0, 1}, 0}};
        TS_ASSERT_THROWS(validator.validateDefinition(zero, Operation::Division, 2),
                         const kenken::error::InvalidQuotient&);
    }
};
