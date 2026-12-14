#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorMedium : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Medium; }

private:
    std::vector<Cage> buildCages() const override { return this->buildSumCages(3); }
};
