#pragma once

#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "Cell.hpp"

class CageValidator {
public:
    void validateDefinition(const std::vector<Cell>& cells)
    {
        rawCells_.clear();
        validateNotEmpty(cells);
        validateUniqueCoordinates(cells);
    }

private:
    std::unordered_set<CellRaw, CellRawHash> rawCells_;

    void validateNotEmpty(const std::vector<Cell>& cells) const
    {
        if (cells.empty()) {
            throw std::invalid_argument("cage cannot be empty");
        }
    }

    void validateUniqueCoordinates(const std::vector<Cell>& cells)
    {
        for (const auto& cell : cells) {
            if (!rawCells_.insert(cell.loc).second) {
                throw std::invalid_argument("cage cannot have duplicate cells");
            }
        }
    }
};
