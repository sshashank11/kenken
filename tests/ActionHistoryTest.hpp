#pragma once

#include <utility>
#include <cxxtest/TestSuite.h>
#include "../user_solution/ActionHistory.hpp"

class ActionHistoryTest : public CxxTest::TestSuite {
    using Action = kenken::user::Action;
    using ActionType = kenken::user::ActionType;
    using ActionHistory = kenken::user::ActionHistory;

    const Action insert{{1, 2}, 0, 3};
    const Action replace{{1, 2}, 3, 4};
    const Action remove{{1, 2}, 4, 0};

public:
    void testActionTypesAndTraversal()
    {
        TS_ASSERT(insert.type() == ActionType::Insert);
        TS_ASSERT(replace.type() == ActionType::Replace);
        TS_ASSERT(remove.type() == ActionType::Delete);

        ActionHistory history;
        TS_ASSERT(!history.undo());
        TS_ASSERT(!history.redo());
        history.record(insert);
        history.record(replace);
        history.record(remove);
        TS_ASSERT(!history.canRedo());

        TS_ASSERT(history.undo() == remove);
        TS_ASSERT(history.undo() == replace);
        TS_ASSERT(history.undo() == insert);
        TS_ASSERT(!history.canUndo());
        TS_ASSERT(!history.undo());

        TS_ASSERT(history.redo() == insert);
        TS_ASSERT(history.redo() == replace);
        TS_ASSERT(history.redo() == remove);
        TS_ASSERT(!history.redo());
    }

    void testNewEditDiscardsOnlyTheUndoneActions()
    {
        ActionHistory history;
        history.record(insert);
        history.record(replace);
        history.record(remove);
        history.undo();
        history.undo();

        const Action other{{0, 0}, 0, 1};
        history.record(other);
        TS_ASSERT(!history.redo());
        TS_ASSERT(history.undo() == other);
        TS_ASSERT(history.undo() == insert);
        TS_ASSERT(!history.undo());

        history.record(other);
        TS_ASSERT(!history.redo());
        TS_ASSERT(history.undo() == other);
        TS_ASSERT(!history.undo());
        TS_ASSERT(history.redo() == other);
    }

    void testMovePreservesTheCursorAndClearDropsBothDirections()
    {
        ActionHistory history;
        history.record(insert);
        history.record(replace);
        history.undo();

        ActionHistory moved(std::move(history));
        TS_ASSERT(moved.redo() == replace);
        history.record(insert);
        history = std::move(moved);
        TS_ASSERT(history.undo() == replace);
        history.clear();
        TS_ASSERT(!history.canUndo());
        TS_ASSERT(!history.canRedo());
        history.record(insert);
        TS_ASSERT(history.undo() == insert);
    }
};
