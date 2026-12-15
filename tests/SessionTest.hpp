#pragma once

#include <cxxtest/TestSuite.h>
#include "GridFixture.hpp"
#include "../play/Session.hpp"

class SessionTest : public CxxTest::TestSuite {
    static constexpr auto S = PuzzleSize::x4;

public:
    void testCluesAndAnswersStaySeparate()
    {
        const test::GridFixture<S> fixture;
        auto cages = fixture.cages;
        cages.erase(cages.begin(), cages.begin() + 2);
        cages.emplace_back(std::vector<Cell>{{{0, 0}, 1}, {{0, 1}, 4}}, 5, Operation::Addition);
        const kenken::play::Session<S> session(Puzzle<S>(std::move(cages), Difficulty::Easy));

        TS_ASSERT_EQUALS(session.size(), 4u);
        TS_ASSERT(session.getDifficulty() == Difficulty::Easy);
        TS_ASSERT_EQUALS(session.clues().size(), 15u);
        const auto& clue = session.clues().back();
        const std::vector<CellRaw> expected{{0, 0}, {0, 1}};
        TS_ASSERT(clue.cells == expected);
        TS_ASSERT_EQUALS(clue.target, 5);
        TS_ASSERT(clue.operation == Operation::Addition);
        TS_ASSERT_EQUALS(session.answers().valueAt(0, 1), 0);
        TS_ASSERT(!session.answers().canUndo());
        TS_ASSERT_EQUALS(session.mismatchedCells().size(), 16u);
    }

    void testRevealShowsSolutionWithoutChangingEntriesOrScoring()
    {
        const test::GridFixture<S> fixture;
        kenken::play::Session<S> session(Puzzle<S>(fixture.cages, Difficulty::Easy));
        auto& answers = session.answers();
        answers.setValue(0, 1, 2);
        answers.setValue(2, 3, 1);
        answers.undo();
        const auto before = answers.values();
        TS_ASSERT_EQUALS(session.displayValueAt(0, 1), 2);
        TS_ASSERT_EQUALS(session.displayValueAt(2, 3), 0);
        session.giveUp();
        TS_ASSERT(session.gaveUp());
        TS_ASSERT(!session.isSolved());
        TS_ASSERT(answers.values() == before);
        TS_ASSERT(answers.canRedo());
        for (int x = 0; x < fixture.N; ++x)
            for (int y = 0; y < fixture.N; ++y)
                TS_ASSERT_EQUALS(session.displayValueAt(x, y), fixture.solution[x][y]);
    }

    void testEditsAndHistoryUpdateTheSolvedState()
    {
        const test::GridFixture<S> fixture;
        kenken::play::Session<S> session(Puzzle<S>(fixture.cages, Difficulty::Easy));
        auto& answers = session.answers();
        TS_ASSERT(!session.isSolved());
        for (int x = 0; x < fixture.N; ++x)
            for (int y = 0; y < fixture.N; ++y)
                answers.setValue(x, y, fixture.solution[x][y]);
        TS_ASSERT(session.isSolved());
        TS_ASSERT(session.mismatchedCells().empty());
        session.giveUp();
        TS_ASSERT(!session.gaveUp());
        TS_ASSERT(session.isSolved());

        answers.setValue(0, 1, 2);
        const std::vector<CellRaw> expected{{0, 1}};
        TS_ASSERT(session.mismatchedCells() == expected);
        answers.handleKey('z');
        TS_ASSERT(session.isSolved());
        answers.handleKey('y');
        TS_ASSERT(!session.isSolved());
    }
};
