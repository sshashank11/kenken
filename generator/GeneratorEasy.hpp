#pragma once

#include "iGenerator.hpp"

template <PuzzleSize S> class GeneratorEasy : public iGenerator<S> {
public:
    Difficulty getDifficulty() const override { return Difficulty::Easy; }

private:
    std::vector<Cage> buildCages() const override { return this->buildSumCages(2); }
};
