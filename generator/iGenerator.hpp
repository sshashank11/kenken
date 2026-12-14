#pragma once

#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "PuzzleBuilder.hpp"
#include "../model/Puzzle.hpp"
#include "../validation/CageValidator.hpp"
#include "../validation/GridValidator.hpp"
#include "../validation/UniquenessValidator.hpp"

template <PuzzleSize S> class iGenerator {
public:
    virtual ~iGenerator() = default;
    virtual Difficulty getDifficulty() const = 0;

    void validate(const std::vector<Cage>& cages) const
    {
        if (!validateAndCheckUniqueness(cages))
            throw std::invalid_argument("Puzzle must have exactly one solution");
    }

    Puzzle<S> generate() const
    {
        std::mt19937 rng(std::random_device{}());
        return generate(rng);
    }

    Puzzle<S> generate(std::mt19937& rng) const
    {
        // Retry cheap partitions before replacing the underlying Latin square.
        for (int board = 0; board < 100; ++board) {
            PuzzleBuilder<S> builder(rng, rules());
            for (int attempt = 0; attempt < 100; ++attempt) {
                auto cages = builder.tryLayout();
                if (cages.empty())
                    continue;
                if (validateAndCheckUniqueness(cages))
                    return Puzzle<S>(std::move(cages), getDifficulty());
            }
        }
        throw std::runtime_error("Could not generate a unique puzzle within the retry limit");
    }

protected:
    virtual GeneratorRules rules() const = 0;

private:
    static bool validateAndCheckUniqueness(const std::vector<Cage>& cages)
    {
        GridValidator<S>{}.validateDefinition(cages);
        CageValidator validator;
        for (const auto& cage : cages) {
            validator.validateDefinition(cage.getCells(), cage.getOperation(), cage.getTarget());
        }
        return UniquenessValidator<S>{}.hasUniqueSolution(cages);
    }
};
