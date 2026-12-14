#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorDifficult : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Difficult; }

private:
    std::vector<Cage> buildCages() const override { return this->buildSumCages(4); }
};
