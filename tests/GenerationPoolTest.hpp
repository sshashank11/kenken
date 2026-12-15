#pragma once

#include <cstdint>
#include <future>
#include <random>
#include <vector>
#include <cxxtest/TestSuite.h>
#include "../play/GenerationPool.hpp"

class GenerationPoolTest : public CxxTest::TestSuite {
    using GenerationPool = kenken::play::GenerationPool;

    template <PuzzleSize S>
    void checkSession(kenken::play::Session<S> session, const iGenerator<S>& generator)
    {
        // The same seed must give the same clues and solution as direct generation.
        std::mt19937 rng(42);
        const auto puzzle = generator.generate(rng);
        TS_ASSERT(session.getDifficulty() == generator.getDifficulty());
        TS_ASSERT_EQUALS(session.size(), puzzle.size());
        TS_ASSERT(!session.isSolved());
        TS_ASSERT(!session.answers().canUndo());
        TS_ASSERT_EQUALS(session.mismatchedCells().size(), puzzle.size() * puzzle.size());

        const auto& cages = puzzle.grid().cages();
        TS_ASSERT_EQUALS(session.clues().size(), cages.size());
        for (std::size_t i = 0; i < cages.size(); ++i) {
            const auto& clue = session.clues().at(i);
            TS_ASSERT_EQUALS(clue.target, cages[i].getTarget());
            TS_ASSERT(clue.operation == cages[i].getOperation());
            const auto& cells = cages[i].getCells();
            TS_ASSERT_EQUALS(clue.cells.size(), cells.size());
            for (std::size_t j = 0; j < cells.size(); ++j) {
                const auto [x, y] = cells[j].loc;
                TS_ASSERT(clue.cells.at(j) == cells[j].loc);
                TS_ASSERT_EQUALS(session.answers().valueAt(x, y), 0);
                session.answers().setValue(x, y, cells[j].value);
            }
        }
        TS_ASSERT(session.isSolved());
    }

    template <PuzzleSize S> void checkDifficulties(GenerationPool& pool)
    {
        auto easy = pool.submit<S>(Difficulty::Easy, 42);
        auto medium = pool.submit<S>(Difficulty::Medium, 42);
        auto difficult = pool.submit<S>(Difficulty::Difficult, 42);

        checkSession(easy.get(), GeneratorEasy<S>{});
        checkSession(medium.get(), GeneratorMedium<S>{});
        checkSession(difficult.get(), GeneratorDifficult<S>{});
    }

public:
    void testAllSizesAndDifficulties()
    {
        GenerationPool pool(3, 2);
        checkDifficulties<PuzzleSize::x4>(pool);
        checkDifficulties<PuzzleSize::x5>(pool);
        checkDifficulties<PuzzleSize::x6>(pool);
    }

    void testRequestsKeepIndependentAnswersAfterThePoolCloses()
    {
        constexpr auto S = PuzzleSize::x5;
        GenerationPool pool(2, 3);
        auto first = pool.trySubmit<S>(Difficulty::Medium, 0);
        auto second = pool.submit<S>(Difficulty::Medium, 0);
        auto other = pool.submit<PuzzleSize::x4>(Difficulty::Easy);
        pool.close();

        auto a = first.value().get();
        auto b = second.get();
        a.answers().setValue(1, 2, 3);
        TS_ASSERT_EQUALS(b.answers().valueAt(1, 2), 0);
        TS_ASSERT(!b.answers().canUndo());
        TS_ASSERT(other.get().getDifficulty() == Difficulty::Easy);
        TS_ASSERT_THROWS(pool.submit<S>(Difficulty::Easy), const std::logic_error&);
    }

    void testConcurrentProducersShareOneQueueSlot()
    {
        GenerationPool pool(2, 1);
        auto batch = [&pool](Difficulty difficulty) {
            std::vector<std::future<kenken::play::Session<PuzzleSize::x4>>> requests;
            for (std::uint32_t seed = 0; seed < 12; ++seed)
                requests.push_back(pool.submit<PuzzleSize::x4>(difficulty, seed));
            return requests;
        };
        auto easy = std::async(std::launch::async, batch, Difficulty::Easy);
        auto medium = std::async(std::launch::async, batch, Difficulty::Medium);
        for (auto& request : easy.get())
            TS_ASSERT(request.get().getDifficulty() == Difficulty::Easy);
        for (auto& request : medium.get())
            TS_ASSERT(request.get().getDifficulty() == Difficulty::Medium);
    }

    void testInvalidDifficultyFailsOnlyItsRequest()
    {
        GenerationPool pool(1, 2);
        auto bad = pool.submit<PuzzleSize::x4>(static_cast<Difficulty>(99), 42);
        auto good = pool.submit<PuzzleSize::x4>(Difficulty::Easy, 42);
        TS_ASSERT_THROWS((void)bad.get(), const std::invalid_argument&);
        TS_ASSERT(good.get().getDifficulty() == Difficulty::Easy);
    }
};
