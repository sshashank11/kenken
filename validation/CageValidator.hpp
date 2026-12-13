#pragma once

#include <limits>
#include <unordered_set>
#include <vector>
#include <cstdlib>
#include <algorithm>

#include "../error/CageErrors.hpp"
#include "../model/Cell.hpp"
#include "../model/Operation.hpp"

class CageValidator {
public:
    void validateDefinition(const std::vector<Cell>& cells, Operation op, int target)
    {
        rawCells_.clear();
        validateNotEmpty(cells, op, target);
        validateUniqueCoordinates(cells);
        validateAdjacentCell(cells.front().loc);
        validateCageSize(cells, op);
        validateOperationMet(cells, op, target);
    }

private:
    std::unordered_set<CellRaw, CellRawHash> rawCells_;

    void validateNotEmpty(const std::vector<Cell>& cells, Operation op, int target) const
    {
        if (cells.empty()) {
            throw kenken::error::EmptyCage{operationToString(op), target};
        }
    }

    void validateUniqueCoordinates(const std::vector<Cell>& cells)
    {
        // Build the membership set for DFS and report the first repeated coordinate.
        rawCells_.reserve(cells.size());
        for (const auto& cell : cells) {
            if (!rawCells_.insert(cell.loc).second) {
                throw kenken::error::DuplicateCell{cell.loc.x, cell.loc.y};
            }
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
            throw kenken::error::DisconnectedCage{start.x, start.y, visited.size(), rawCells_.size()};
        }
    }

    void validateCageSize(const std::vector<Cell>& cells, Operation op) const
    {
        const auto size = cells.size();
        if ((op == Operation::None && size != 1) ||
            ((op == Operation::Subtraction || op == Operation::Division) && size != 2) ||
            ((op == Operation::Addition || op == Operation::Multiplication) && size < 2)) {
            throw kenken::error::InvalidCageSize{operationToString(op), size};
        }
    }

    void validateOperationMet(const std::vector<Cell>& cells, Operation op, int target) const
    {
        // operation: none
        if (op == Operation::None) {
            int cellValue =
                (cells.begin())
                    ->value; // get first iterator in cells, dereference and access cell value

            if (cellValue != target) {
                throw kenken::error::InvalidSingleCell(cellValue, target);
            }
        }

        // operation: addition
        if (op == Operation::Addition) {
            int sum = 0;
            for (const auto& cell : cells) {
                sum += cell.value;
            }

            if (sum != target) {
                throw kenken::error::InvalidSum{sum, target};
            }
        }

        // operation: subtraction
        if (op == Operation::Subtraction) {
            const int diff = std::abs(cells[0].value - cells[1].value);

            if (diff != target) {
                throw kenken::error::InvalidDifference{diff, target};
            }
        }

        // operation: division
        if (op == Operation::Division) {

            auto minNumofCageValue =
                std::min_element(cells.begin(), cells.end(),
                                 [](const Cell& a, const Cell& b) { return a.value < b.value; });

            auto maxNumofCageValue =
                std::max_element(cells.begin(), cells.end(),
                                 [](const Cell& a, const Cell& b) { return a.value < b.value; });

            // min and max are iterators for all cells in cages

            int minNum = minNumofCageValue->value;
            int maxNum = maxNumofCageValue->value;

            if (minNum == 0 || maxNum % minNum != 0 || maxNum / minNum != target) {
                throw kenken::error::InvalidQuotient{maxNum, minNum, target};
            }
        }

        // operation: multiplication
        if (op == Operation::Multiplication) {
            int product = 1; // may need to cast to long long for values above 12!

            for (const auto& cell : cells) {
                product *= cell.value;
            }

            if (product != target) {
                throw kenken::error::InvalidProduct{product, target};
            }
        }
    }
};
