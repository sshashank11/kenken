#pragma once

#include <cxxtest/TestSuite.h>
#include "../play/BoardNavigation.hpp"
#include "../play/Session.hpp"

class BoardNavigationTest : public CxxTest::TestSuite {
    using Direction = kenken::play::Direction;
    using Navigation = kenken::play::BoardNavigation;
    using Clue = kenken::play::Clue;

    // The middle four cells form one cage, with singletons on the perimeter.
    static Navigation board()
    {
        std::vector<Clue> clues{{{{1, 1}, {1, 2}, {2, 1}, {2, 2}}, 10, Operation::Addition}};
        for (int x = 0; x < 4; ++x)
            for (int y = 0; y < 4; ++y)
                if (x == 0 || y == 0 || x == 3 || y == 3)
                    clues.push_back({{{x, y}}, 1, Operation::None});
        return Navigation(4, clues);
    }

public:
    void testOrdinaryStepsVisitCellsWithinACage()
    {
        const auto nav = board();
        TS_ASSERT((nav.move({1, 1}, Direction::Right, false) == CellRaw{1, 2}));
        TS_ASSERT((nav.move({2, 2}, Direction::Up, false) == CellRaw{1, 2}));
        TS_ASSERT((nav.move({0, 0}, Direction::Left, false) == CellRaw{0, 0}));
    }

    void testJumpCrossesExactlyOneBoundaryInEveryDirection()
    {
        const auto nav = board();
        TS_ASSERT((nav.move({1, 1}, Direction::Right, true) == CellRaw{1, 3}));
        TS_ASSERT((nav.move({2, 2}, Direction::Left, true) == CellRaw{2, 0}));
        TS_ASSERT((nav.move({1, 1}, Direction::Down, true) == CellRaw{3, 1}));
        TS_ASSERT((nav.move({2, 2}, Direction::Up, true) == CellRaw{0, 2}));
        TS_ASSERT((nav.move({0, 1}, Direction::Down, true) == CellRaw{1, 1}));
        TS_ASSERT((nav.move({3, 2}, Direction::Down, true) == CellRaw{3, 2}));
    }

    void testCageAtBoardEdgeAndInvalidCoordinates()
    {
        std::vector<Clue> rows;
        for (int x = 0; x < 4; ++x)
            rows.push_back({{{x, 0}, {x, 1}, {x, 2}, {x, 3}}, 10, Operation::Addition});
        const Navigation nav(4, rows);
        TS_ASSERT((nav.move({2, 1}, Direction::Right, true) == CellRaw{2, 1}));
        TS_ASSERT_THROWS(nav.cageAt({4, 0}), const std::out_of_range&);
        rows.pop_back();
        TS_ASSERT_THROWS(Navigation(4, rows), const std::invalid_argument&);
    }
};
