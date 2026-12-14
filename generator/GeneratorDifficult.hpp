#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorDifficult : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Difficult; }

private:
    GeneratorRules rules() const override
    {
        return {
            .maxCageSize = 5,
            .minSinglePercent = 0,
            .maxSinglePercent = 5,
            .operations = {Operation::Addition, Operation::Subtraction,
                           Operation::Multiplication, Operation::Division},
        };
    }
};
