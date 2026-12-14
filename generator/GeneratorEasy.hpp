#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorEasy : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Easy; }

private:
    GeneratorRules rules() const override
    {
        return {
            .maxCageSize = 2,
            .minSinglePercent = 20,
            .maxSinglePercent = 35,
            .operations = {Operation::Addition, Operation::Subtraction},
        };
    }
};
