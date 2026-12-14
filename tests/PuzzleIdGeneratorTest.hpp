#pragma once

#include <algorithm>
#include <cstdlib>
#include <string_view>
#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"
#include "../puzzle_id/PuzzleIdGenerator.hpp"

class PuzzleIdGeneratorTest : public CxxTest::TestSuite {
    using Puzzle4 = Puzzle<PuzzleSize::x4>;

    template <PuzzleSize S> void checkId(PuzzleIdGenerator& ids, const std::string& expected)
    {
        const Puzzle<S> puzzle(test::GridFixture<S>().cages, Difficulty::Easy);
        const auto id = ids.generate(puzzle);
        TS_ASSERT_EQUALS(id, expected);
        TS_ASSERT_EQUALS(ids.generate(puzzle), id);
        TS_ASSERT_EQUALS(PuzzleIdGenerator{}.generate(puzzle), expected);
    }

    static std::vector<Cage> withPair()
    {
        auto cages = test::GridFixture<PuzzleSize::x4>().cages;
        cages.erase(cages.begin(), cages.begin() + 2);
        cages.emplace_back(std::vector<Cell>{{{0, 0}, 1}, {{0, 1}, 4}}, 4, Operation::Division);
        return cages;
    }

    static Puzzle<PuzzleSize::x6> pairedPuzzle(std::string_view clues)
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

public:
    void testFormatAndRepeatability()
    {
        PuzzleIdGenerator ids;
        checkId<PuzzleSize::x4>(ids, "x4WU29uY8Q");
        checkId<PuzzleSize::x5>(ids, "x56XKiAmFr");
        checkId<PuzzleSize::x6>(ids, "x6FMVxNzKN");
    }

    void testRealShortHashCollision()
    {
        const auto first = pairedPuzzle("======+=+=+=**-++-");
        const auto second = pairedPuzzle("======-++=--++--=*");
        TS_ASSERT_EQUALS(PuzzleIdGenerator{}.generate(second), "x6KuzMz6pY");

        PuzzleIdGenerator ids;
        TS_ASSERT_EQUALS(ids.generate(first), "x6KuzMz6pY");
        TS_ASSERT_EQUALS(ids.generate(second), "x6KuzMz6pZ");
        TS_ASSERT_EQUALS(ids.generate(first), "x6KuzMz6pY");
        TS_ASSERT_EQUALS(ids.generate(second), "x6KuzMz6pZ");
    }

    void testStorageOrderAndDifficultyDoNotChangeIdentity()
    {
        PuzzleIdGenerator ids;
        auto cages = withPair();
        const auto id = ids.generate(Puzzle4(cages, Difficulty::Easy));
        cages.back() = Cage({{{0, 1}, 4}, {{0, 0}, 1}}, 4, Operation::Division);
        TS_ASSERT_EQUALS(ids.generate(Puzzle4(cages, Difficulty::Easy)), id);
        std::reverse(cages.begin(), cages.end());
        TS_ASSERT_EQUALS(ids.generate(Puzzle4(cages, Difficulty::Easy)), id);
        TS_ASSERT_EQUALS(ids.generate(Puzzle4(cages, Difficulty::Difficult)), id);
    }

    void testOperationAndFullTargetArePartOfIdentity()
    {
        PuzzleIdGenerator ids;
        auto cages = withPair();
        const auto pair = cages.back().getCells();
        const auto division = ids.generate(Puzzle4(cages, Difficulty::Easy));
        // Both 4 / 1 and 4 * 1 give the same target.
        cages.back() = Cage(pair, 4, Operation::Multiplication);
        const auto product = ids.generate(Puzzle4(cages, Difficulty::Easy));
        TS_ASSERT_DIFFERS(product, division);
        // Deliberately alter just the high byte of the clue to isolate the target.
        cages.back() = Cage(pair, 260, Operation::Multiplication);
        TS_ASSERT_DIFFERS(ids.generate(Puzzle4(cages, Difficulty::Easy)), product);
    }

    void testSolutionAndCageMembershipArePartOfIdentity()
    {
        // Every row and column sums to 10, even after transposing the solution.
        const test::GridFixture<PuzzleSize::x4> fixture;
        std::vector<Cage> rows, columns, transposed;
        for (int x = 0; x < 4; ++x) {
            std::vector<Cell> row, column, other;
            for (int y = 0; y < 4; ++y) {
                row.push_back({{x, y}, fixture.solution[x][y]});
                column.push_back({{y, x}, fixture.solution[y][x]});
                other.push_back({{x, y}, fixture.solution[y][x]});
            }
            rows.emplace_back(row, 10, Operation::Addition);
            columns.emplace_back(column, 10, Operation::Addition);
            transposed.emplace_back(other, 10, Operation::Addition);
        }
        PuzzleIdGenerator ids;
        const auto id = ids.generate(Puzzle4(rows, Difficulty::Easy));
        TS_ASSERT_DIFFERS(ids.generate(Puzzle4(columns, Difficulty::Easy)), id);
        TS_ASSERT_DIFFERS(ids.generate(Puzzle4(transposed, Difficulty::Easy)), id);
    }
};
