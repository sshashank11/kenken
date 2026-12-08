#pragma once

#include <stdexcept>
#include <unordered_set>
#include <vector>

#include "Cell.hpp"

class CageValidator {
public:
    static void validateDefinition(const std::vector<Cell>& cells)
    {
        if (cells.empty()) {
            throw std::invalid_argument("cage cannot be empty");
        }

        std::unordered_set<CellRaw, CellRawHash> rawCells;

        for (const auto& cell : cells) {
            if (!rawCells.insert(cell.loc).second) {
                throw std::invalid_argument("cage cannot have duplicate cells");
            }
        }
    }
};
