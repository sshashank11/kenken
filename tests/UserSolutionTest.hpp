#pragma once

#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"
#include "../user_solution/Solution.hpp"

class UserSolutionTest : public CxxTest::TestSuite {
    using Solution4 = kenken::user::Solution<PuzzleSize::x4>;
    using Action = kenken::user::Action;

    template <PuzzleSize S> void checkGridComparison()
    {
        const test::GridFixture<S> fixture;
        const Grid<S> grid(fixture.cages);
        kenken::user::Solution<S> answer;
        TS_ASSERT_EQUALS(answer.size(), grid.size());
        TS_ASSERT(!answer.canUndo());
        TS_ASSERT(!answer.canRedo());
        for (int x = 0; x < fixture.N; ++x) {
            for (int y = 0; y < fixture.N; ++y) {
                TS_ASSERT_EQUALS(answer.valueAt(x, y), 0);
                answer.setValue(x, y, fixture.solution[x][y]);
            }
        }
        TS_ASSERT(grid == answer.values());
        answer.erase(1, 2);
        const std::vector<CellRaw> expected{{1, 2}};
        TS_ASSERT(grid.mismatchedCells(answer.values()) == expected);
        answer.undo();
        TS_ASSERT(grid == answer.values());
        answer.redo();
        TS_ASSERT(grid.mismatchedCells(answer.values()) == expected);
    }

public:
    void testFourByFour() { checkGridComparison<PuzzleSize::x4>(); }
    void testFiveByFive() { checkGridComparison<PuzzleSize::x5>(); }
    void testSixBySix() { checkGridComparison<PuzzleSize::x6>(); }

    void testKeyboardUndoAndRedoAcrossCells()
    {
        Solution4 answer;
        const Action insert{{0, 1}, 0, 2};
        const Action replace{{0, 1}, 2, 4};
        const Action other{{0, 3}, 0, 4};
        const Action remove{{0, 1}, 4, 0};

        TS_ASSERT(!answer.handleKey('z'));
        TS_ASSERT(answer.setValue(0, 1, 2) == insert);
        TS_ASSERT(answer.setValue(0, 1, 4) == replace);
        TS_ASSERT(answer.setValue(0, 3, 4) == other);
        TS_ASSERT(answer.erase(0, 1) == remove);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 0);

        TS_ASSERT(answer.handleKey('z') == remove);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 4);
        TS_ASSERT(answer.handleKey('Z') == other);
        TS_ASSERT_EQUALS(answer.valueAt(0, 3), 0);
        TS_ASSERT(answer.undo() == replace);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 2);
        TS_ASSERT(answer.undo() == insert);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 0);
        TS_ASSERT(!answer.canUndo());

        TS_ASSERT(answer.handleKey('y') == insert);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 2);
        TS_ASSERT(answer.handleKey('Y') == replace);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 4);
        TS_ASSERT(answer.redo() == other);
        TS_ASSERT_EQUALS(answer.valueAt(0, 3), 4);
        TS_ASSERT(answer.redo() == remove);
        TS_ASSERT_EQUALS(answer.valueAt(0, 1), 0);
        TS_ASSERT(!answer.handleKey('y'));
    }

    void testOnlyARealEditReplacesTheRedoPath()
    {
        Solution4 answer;
        answer.setValue(0, 0, 1);
        answer.setValue(1, 0, 2);
        answer.undo();
        TS_ASSERT(!answer.setValue(0, 0, 1));
        TS_ASSERT(!answer.erase(1, 0));
        TS_ASSERT(!answer.handleKey('a'));
        TS_ASSERT(answer.canRedo());
        answer.redo();
        TS_ASSERT_EQUALS(answer.valueAt(1, 0), 2);
        answer.undo();
        answer.setValue(2, 3, 3);
        TS_ASSERT(!answer.canRedo());
        TS_ASSERT(!answer.redo());
        TS_ASSERT_EQUALS(answer.valueAt(1, 0), 0);
        TS_ASSERT_EQUALS(answer.valueAt(2, 3), 3);
    }

    void testResetRestoresAllEditedCellsInOneUndo()
    {
        Solution4 answer;
        answer.setValue(0, 1, 2);
        answer.setValue(0, 1, 4);
        answer.setValue(1, 2, 3);
        answer.setValue(3, 3, 1);
        answer.erase(1, 2);
        const auto before = answer.values();
        const auto reset = answer.handleKey('R');
        TS_ASSERT(reset && reset->type() == kenken::user::ActionType::Reset);
        TS_ASSERT(reset && reset->cleared.size() == 2);
        TS_ASSERT(answer.values() == Solution4::Values{});
        TS_ASSERT(!answer.reset());
        TS_ASSERT(answer.undo() == reset);
        TS_ASSERT(answer.values() == before);
        TS_ASSERT(answer.redo() == reset);
        TS_ASSERT(answer.values() == Solution4::Values{});
        answer.undo();
        answer.undo();
        TS_ASSERT_EQUALS(answer.valueAt(1, 2), 3);
    }

    void testResetOnlyDiscardsRedoWhenSomethingWasCleared()
    {
        Solution4 answer;
        answer.setValue(3, 2, 4);
        answer.undo();
        TS_ASSERT(!answer.handleKey('r'));
        TS_ASSERT(answer.canRedo());
        answer.redo();
        answer.setValue(0, 1, 1);
        answer.undo();
        TS_ASSERT(answer.handleKey('r'));
        TS_ASSERT(!answer.canRedo());
        answer.undo();
        answer.setValue(0, 0, 3);
        TS_ASSERT(!answer.canRedo());
    }

    void testInvalidInputLeavesAnswersAndHistoryIntact()
    {
        Solution4 answer;
        answer.setValue(1, 2, 4);
        answer.undo();
        const auto before = answer.values();
        for (int value : {-1, 0, 5}) {
            TS_ASSERT_THROWS(answer.setValue(1, 2, value),
                             const kenken::error::CellValueOutOfRange&);
        }
        for (auto loc : {CellRaw{-1, 0}, CellRaw{0, -1}, CellRaw{4, 0}, CellRaw{0, 4}}) {
            TS_ASSERT_THROWS(answer.valueAt(loc.x, loc.y),
                             const kenken::error::CoordinateOutOfBounds&);
            TS_ASSERT_THROWS(answer.setValue(loc.x, loc.y, 1),
                             const kenken::error::CoordinateOutOfBounds&);
            TS_ASSERT_THROWS(answer.erase(loc.x, loc.y),
                             const kenken::error::CoordinateOutOfBounds&);
        }
        TS_ASSERT(answer.values() == before);
        TS_ASSERT(!answer.canUndo());
        TS_ASSERT(answer.canRedo());
        answer.redo();
        TS_ASSERT_EQUALS(answer.valueAt(1, 2), 4);
    }
};
