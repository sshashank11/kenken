#pragma once

#include <cxxtest/TestSuite.h>
#include "../generator/GeneratorEasy.hpp"
#include "../generator/GeneratorMedium.hpp"
#include "../generator/GeneratorDifficult.hpp"
#include "GridFixture.hpp"

class GeneratorTest : public CxxTest::TestSuite {
    template <PuzzleSize S> void checkGenerators()
    {
        GeneratorEasy<S> easy;
        GeneratorMedium<S> medium;
        GeneratorDifficult<S> difficult;
        const iGenerator<S>* generators[] = {&easy, &medium, &difficult};
        const Difficulty levels[] = {Difficulty::Easy, Difficulty::Medium, Difficulty::Difficult};
        for (int i = 0; i < 3; ++i) {
            const auto puzzle = generators[i]->generate();
            TS_ASSERT(puzzle.getDifficulty() == levels[i]);
            TS_ASSERT_EQUALS(puzzle.size(), static_cast<std::size_t>(S));
        }
    }

public:
    void testRuntimeDispatch()
    {
        checkGenerators<PuzzleSize::x4>();
        checkGenerators<PuzzleSize::x5>();
        checkGenerators<PuzzleSize::x6>();
    }

    void testValidationThroughInterface()
    {
        GeneratorEasy<PuzzleSize::x4> easy;
        const iGenerator<PuzzleSize::x4>& generator = easy;
        auto cages = test::GridFixture<PuzzleSize::x4>().cages;
        cages.front() = Cage({{{0, 0}, 1}}, 2, Operation::None);
        TS_ASSERT_THROWS(generator.validate(cages), const kenken::error::InvalidSingleCell&);
        cages.pop_back();
        TS_ASSERT_THROWS(generator.validate(cages), const kenken::error::IncompleteGrid&);
    }
};
