#pragma once

#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"
#include "../generator/GeneratorEasy.hpp"
#include "../validation/UniquenessValidator.hpp"

class UniquenessValidatorTest : public CxxTest::TestSuite {
    const UniquenessValidator<PuzzleSize::x4> validator{};

public:
    void testCluesAloneDetermineSolution()
    {
        auto cages = test::GridFixture<PuzzleSize::x4>().cages;
        // Replace the first two givens (1, 4) with a single clue and blank values.
        cages.erase(cages.begin(), cages.begin() + 2);
        const std::vector<Cell> pair{{{0, 0}, 0}, {{0, 1}, 0}};
        cages.emplace_back(pair, 4, Operation::Division);
        TS_ASSERT(validator.hasUniqueSolution(cages));
        cages.back() = Cage(pair, 3, Operation::Subtraction);
        TS_ASSERT(validator.hasUniqueSolution(cages));
        cages.back() = Cage(pair, 4, Operation::Multiplication);
        TS_ASSERT(validator.hasUniqueSolution(cages));
        cages.back() = Cage(pair, 5, Operation::Addition);
        TS_ASSERT(validator.hasUniqueSolution(cages));
        cages.back() = Cage(pair, 2, Operation::Division);
        TS_ASSERT(!validator.hasUniqueSolution(cages));
    }

    void testValidStoredAnswerDoesNotImplyUniqueness()
    {
        // A sum of 10 for every row permits every 4x4 Latin square.
        const test::GridFixture<PuzzleSize::x4> fixture;
        std::vector<Cage> cages;
        for (int x = 0; x < 4; ++x) {
            std::vector<Cell> row;
            for (int y = 0; y < 4; ++y)
                row.push_back({{x, y}, fixture.solution[x][y]});
            cages.emplace_back(row, 10, Operation::Addition);
        }
        TS_ASSERT(!validator.hasUniqueSolution(cages));
        GeneratorEasy<PuzzleSize::x4> generator;
        TS_ASSERT_THROWS(generator.validate(cages), const std::invalid_argument&);
    }

    void testMissingOrOverlappingCellsAreRejected()
    {
        auto cages = test::GridFixture<PuzzleSize::x4>().cages;
        cages.pop_back();
        TS_ASSERT(!validator.hasUniqueSolution(cages));
        cages.push_back(test::singleCell(0, 0, 1));
        TS_ASSERT(!validator.hasUniqueSolution(cages));
    }
};
