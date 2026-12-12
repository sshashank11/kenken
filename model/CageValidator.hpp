#pragma once

#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <vector>
#include <cstdlib>

#include "Cell.hpp"
#include "Operation.hpp"

class CageValidator {
public:
    void validateDefinition(const std::vector<Cell>& cells, Operation op, int target)
    {
        rawCells_.clear();
        validateNotEmpty(cells);

        // Build the cage membership set for checks such as DFS connectivity.
        rawCells_ = [&cells] {
            std::unordered_set<CellRaw, CellRawHash> locations;
            locations.reserve(cells.size());
            for (const auto& cell : cells) {
                locations.insert(cell.loc);
            }
            return locations;
        }();

        validateUniqueCoordinates(cells);
        validateAdjacentCell(cells.front().loc);
        validateSubtractionCriteria(cells, op);
        validateOperationMet(cells, op, target);
    }

private:
    std::unordered_set<CellRaw, CellRawHash> rawCells_;

    void validateNotEmpty(const std::vector<Cell>& cells) const
    {
        if (cells.empty()) {
            throw std::invalid_argument("cage cannot be empty");
        }
    }

    void validateUniqueCoordinates(const std::vector<Cell>& cells) const
    {
        // A set collapses duplicate locations, so its size must match the input.
        if (rawCells_.size() != cells.size()) {
            throw std::invalid_argument("cage cannot have duplicate cells");
        }
    }

    void validateAdjacentCell(const CellRaw& start) const
    {
        std::unordered_set<CellRaw, CellRawHash> visited;
        std::vector<CellRaw> pending{start}; // vector used as stack
        visited.insert(start);

        const auto visitNeighbor = [&](CellRaw neighbor) {
            if (rawCells_.contains(neighbor) && visited.insert(neighbor).second) {
                pending.push_back(neighbor);
            }
        };

        while (!pending.empty()) {
            const CellRaw cell = pending.back();
            pending.pop_back();

            if (cell.x > std::numeric_limits<int>::min())
                visitNeighbor({cell.x - 1, cell.y});
            if (cell.x < std::numeric_limits<int>::max())
                visitNeighbor({cell.x + 1, cell.y});
            if (cell.y > std::numeric_limits<int>::min())
                visitNeighbor({cell.x, cell.y - 1});
            if (cell.y < std::numeric_limits<int>::max())
                visitNeighbor({cell.x, cell.y + 1});
        }

        if (visited.size() != rawCells_.size()) {
            throw std::invalid_argument("cage must be connected");
        }
    }

    void validateSubtractionCriteria(const std::vector<Cell>& cells, Operation op) const
    {
        if (op == Operation::Subtraction && cells.size() != 2) {
            throw std::invalid_argument("subtractrion cage must strictly be size 2");
        }
    }

    void validateOperationMet(const std::vector<Cell>& cells, Operation op, int target) const
    {
        // operation: addition
        if (op == Operation::Addition) {
            int sum = 0;
            for (const auto& cell : cells) {
                sum += cell.value;
            }

            if (sum != target) {
                throw std::invalid_argument("cage values must add up to the target");
            }
        }

        if (op == Operation::Subtraction) {
            int diff = (cells[0]).value - (cells[1]).value;

            if (std::abs(diff) != target) {
                throw std::invalid_argument("cage values must subtract to target");
            }
        }
    }
};
