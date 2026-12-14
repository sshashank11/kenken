#pragma once

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <variant>
#include <cxxtest/TestSuite.h>

#include "../play/PuzzleCache.hpp"
#include "../play/GenerationPool.hpp"
#include "GridFixture.hpp"

class PuzzleCacheTest : public CxxTest::TestSuite {
    using Cache = kenken::play::PuzzleCache;
    template <PuzzleSize S> using Session = kenken::play::Session<S>;
    static constexpr auto S4 = PuzzleSize::x4;
    static constexpr auto S6 = PuzzleSize::x6;
    std::filesystem::path directory;

    template <PuzzleSize S> void checkBoard(Session<S>& board, const Puzzle<S>& original)
    {
        TS_ASSERT(!board.isSolved());
        TS_ASSERT(!board.answers().canUndo());
        TS_ASSERT(!board.answers().canRedo());
        TS_ASSERT_EQUALS(board.clues().size(), original.grid().cages().size());
        for (std::size_t i = 0; i < board.clues().size(); ++i) {
            const auto& clue = board.clues()[i];
            const auto& cage = original.grid().cages().at(i);
            TS_ASSERT_EQUALS(clue.target, cage.getTarget());
            TS_ASSERT(clue.operation == cage.getOperation());
            TS_ASSERT_EQUALS(clue.cells.size(), cage.getCells().size());
            for (std::size_t j = 0; j < clue.cells.size(); ++j) {
                const auto& cell = cage.getCells().at(j);
                TS_ASSERT(clue.cells[j] == cell.loc);
                const auto [x, y] = cell.loc;
                TS_ASSERT_EQUALS(board.answers().valueAt(x, y), 0);
                board.answers().setValue(x, y, cell.value);
            }
        }
        TS_ASSERT(board.isSolved());
    }

    template <PuzzleSize S> void roundTrip(const iGenerator<S>& generator)
    {
        std::mt19937 rng(42);
        const auto original = generator.generate(rng);
        kenken::play::GenerationPool pool(1, 1);
        auto played = pool.submit<S>(generator.getDifficulty(), 42).get();
        checkBoard(played, original);
        played.answers().erase(0, 0);
        played.answers().undo();
        TS_ASSERT(played.isSolved() && played.answers().canUndo() && played.answers().canRedo());

        const auto id = Cache(directory).store(played);
        TS_ASSERT_EQUALS(id, PuzzleIdGenerator{}.generate(original));
        Cache reopened(directory);
        auto replay = reopened.replay(id);
        TS_ASSERT(replay.has_value());
        auto& board = std::get<Session<S>>(replay.value());
        TS_ASSERT(board.getDifficulty() == generator.getDifficulty());
        checkBoard(board, original);
        TS_ASSERT_EQUALS(reopened.store(board), id);
        auto again = reopened.replay<S>(id);
        checkBoard(again.value(), original);
    }

public:
    void setUp() override
    {
        const auto root = std::filesystem::temp_directory_path();
        std::random_device rng;
        do {
            directory = root / ("kenken-cache-" + std::to_string(rng()));
        } while (!std::filesystem::create_directory(directory));
    }

    void tearDown() override { std::filesystem::remove_all(directory); }

    void testCompletedSessionsRoundTripForEverySize()
    {
        roundTrip<S4>(GeneratorEasy<S4>{});
        roundTrip<PuzzleSize::x5>(GeneratorMedium<PuzzleSize::x5>{});
        roundTrip<S6>(GeneratorDifficult<S6>{});
    }

    void testCollisionAssignmentsSurviveRestartsAndReverseLookupOrder()
    {
        const auto [first, second] = test::collidingPuzzles();
        TS_ASSERT_EQUALS(Cache(directory).store(first), "x6KuzMz6pY");
        TS_ASSERT_EQUALS(Cache(directory).store(second), "x6KuzMz6pZ");

        const Cache reopened(directory);
        TS_ASSERT_EQUALS(reopened.store(second), "x6KuzMz6pZ");
        TS_ASSERT_EQUALS(reopened.store(first), "x6KuzMz6pY");
        auto a = reopened.replay<S6>("x6KuzMz6pY");
        auto b = reopened.replay<S6>("x6KuzMz6pZ");
        checkBoard(a.value(), first);
        checkBoard(b.value(), second);
    }

    void testRepeatPreservesOriginalOrderAndAllowsAttemptDifficulty()
    {
        auto cages = test::GridFixture<S4>().cages;
        cages.erase(cages.begin(), cages.begin() + 2);
        cages.emplace_back(std::vector<Cell>{{{0, 1}, 4}, {{0, 0}, 1}}, 4, Operation::Division);
        const Puzzle<S4> puzzle(cages, Difficulty::Easy);
        const Cache cache(directory);
        const auto id = cache.store(puzzle);
        cages.back() = Cage({{{0, 0}, 1}, {{0, 1}, 4}}, 4, Operation::Division);
        std::reverse(cages.begin(), cages.end());
        TS_ASSERT_EQUALS(cache.store(Puzzle<S4>(cages, Difficulty::Medium)), id);
        auto saved = cache.replay<S4>(id);
        TS_ASSERT(saved.value().getDifficulty() == Difficulty::Easy);
        checkBoard(saved.value(), puzzle);
        auto attempt = cache.replay<S4>(id, Difficulty::Medium);
        TS_ASSERT(attempt.value().getDifficulty() == Difficulty::Medium);
        checkBoard(attempt.value(), puzzle);
        TS_ASSERT_THROWS(cache.replay(id, static_cast<Difficulty>(99)),
                         const std::invalid_argument&);
    }

    void testMissingMalformedWrongSizeAndCaseChangedIds()
    {
        const Cache cache(directory / "new");
        TS_ASSERT(!cache.replay("x4WU29uY8Q"));
        const Puzzle<S4> puzzle(test::GridFixture<S4>().cages, Difficulty::Medium);
        TS_ASSERT_EQUALS(cache.store(puzzle), "x4WU29uY8Q");
        TS_ASSERT(cache.replay("x4WU29uY8Q"));
        TS_ASSERT(!cache.replay("x4wU29uY8Q"));
        TS_ASSERT(!cache.replay("X4WU29uY8Q"));
        TS_ASSERT(!cache.replay<S6>("x4WU29uY8Q"));
        TS_ASSERT(!cache.replay(""));
        TS_ASSERT(!cache.replay("x4"));
        TS_ASSERT(!cache.replay("x4../abcde"));
        TS_ASSERT(!cache.replay("x4WU29uY8Q0"));
    }

    void testDamagedRecordIsNeverReassigned()
    {
        const auto [first, second] = test::collidingPuzzles();
        const auto id = Cache(directory).store(first);
        const auto file = std::filesystem::directory_iterator(directory)->path();
        std::filesystem::resize_file(file, std::filesystem::file_size(file) - 1);
        const Cache reopened(directory);
        TS_ASSERT_THROWS(reopened.replay(id), const std::runtime_error&);
        TS_ASSERT_THROWS(reopened.store(second), const std::runtime_error&);
        TS_ASSERT_THROWS(reopened.store(first), const std::runtime_error&);
    }

    void testInvalidPuzzleIsRejectedBeforePublication()
    {
        const Cache cache(directory);
        auto cages = test::GridFixture<S4>().cages;
        cages.pop_back();
        TS_ASSERT_THROWS(cache.store(Puzzle<S4>(cages, Difficulty::Easy)),
                         const std::invalid_argument&);
        TS_ASSERT(std::filesystem::is_empty(directory));
    }

    void testFailedWriteDoesNotReserveAnId()
    {
        const auto [first, second] = test::collidingPuzzles();
        const auto path = directory / "boards";
        const Cache cache(path);
        std::filesystem::remove(path);
        TS_ASSERT_THROWS(cache.store(first), const std::ios_base::failure&);
        std::filesystem::create_directory(path);
        TS_ASSERT_EQUALS(cache.store(second), "x6KuzMz6pY");
        TS_ASSERT_EQUALS(cache.store(first), "x6KuzMz6pZ");
    }
};
