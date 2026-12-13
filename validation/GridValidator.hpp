#pragma once

#include "../model/PuzzleSize.hpp"
#include "../model/Cell.hpp"
#include "../model/Cage.hpp"

#include <unordered_set>
#include <stdexcept>
#include <cstddef>


template <PuzzleSize S> class GridValidator {
    static constexpr std::size_t N = static_cast<std::size_t>(S);

public:
    void validateDefinition(const std::vector<Cage>& cages) const
    {
        validateCoordinateBounds(cages);
        validateGridCoverage(cages);
        validateCellValues(cages);
    }

private:
    void validateCoordinateBounds(const std::vector<Cage>& cages) const
    {
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (cell.loc.x < 0 || cell.loc.y < 0 || static_cast<std::size_t>(cell.loc.x) >= N ||
                    static_cast<std::size_t>(cell.loc.y) >= N) {
                    throw std::invalid_argument("cell location out of range");
                }
            }
        }
    }

    void validateGridCoverage(const std::vector<Cage>& cages) const
    {
        std::unordered_set<CellRaw, CellRawHash> rawCells;

        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (!rawCells.insert(cell.loc).second) {
                    throw std::invalid_argument("grid contains duplicate cells");
                }
            }
        }

        if (rawCells.size() != N * N) {
            throw std::invalid_argument("grid contains missing cells");
        }
    }

    void validateCellValues(const std::vector<Cage>& cages) const
    {
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (cell.value < 1 || cell.value > N || cell.value < 1 || cell.value > N) {
                    throw std::invalid_argument("grid contains cell out of bounds");
                }
            }
        }
    }
};
