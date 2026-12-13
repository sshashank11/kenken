#pragma once

#include "../model/PuzzleSize.hpp"
#include "Cell.hpp"
#include "Cage.hpp"

#include <stdexcept>


template <PuzzleSize S> class GridValidator {
    static constexpr std::size_t N = static_cast<std::size_t>(S);

public:
    void validateDefinition(const std::vector<Cage>& cages) const
    {
        validateCoordinateBounds(cages);
    }

private:
    void validCoordinateBounds(const std::vector<Cage>& cages) const
    {
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (cell.loc.x >= N || cell.loc.y >= N) {
                    throw std::invalid_argument("cell location out of range");
                }
            }
        }
    }
};
