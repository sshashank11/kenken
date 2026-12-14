#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorMedium : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Medium; }

private:
    GeneratorRules rules() const override
    {
        return {
            .maxCageSize = 3,
            .minSinglePercent = 5,
            .maxSinglePercent = 15,
            .operations = {Operation::Addition, Operation::Subtraction, Operation::Multiplication},
        };
    }
};
