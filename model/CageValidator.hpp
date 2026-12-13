#pragma once

#include <limits>
#include <unordered_set>
#include <vector>
#include <cstdlib>
#include <algorithm>

#include "../error/CageErrors.hpp"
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
        validateCageSize(cells, op);
        validateOperationMet(cells, op, target);
    }

private:
    std::unordered_set<CellRaw, CellRawHash> rawCells_;

    void validateNotEmpty(const std::vector<Cell>& cells) const
    {
        if (cells.empty()) {
            throw kenken::error::EmptyCage{};
        }
    }

    void validateUniqueCoordinates(const std::vector<Cell>& cells) const
    {
        // A set collapses duplicate locations, so its size must match the input.
        if (rawCells_.size() != cells.size()) {
            throw kenken::error::DuplicateCell{};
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
            throw kenken::error::DisconnectedCage{};
        }
    }

    void validateCageSize(const std::vector<Cell>& cells, Operation op) const
    {
        std::string operation = operationToString(op);
        int size_ = static_cast<int>(cells.size());


        if (op == Operation::None && cells.size() != 1) {
            throw kenken::error::InvalidCageSize{operation, size_};
        }

        if ((op == Operation::Subtraction || op == Operation::Division) && cells.size() != 2) {
            throw kenken::error::InvalidCageSize{operation, size_};
        }

        if ((op == Operation::Addition || op == Operation::Multiplication) && cells.size() < 2) {
            throw kenken::error::InvalidCageSize{operation, size_};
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
                throw kenken::error::InvalidSum{};
            }
        }

        // operation: subtraction
        if (op == Operation::Subtraction) {
            int diff = (cells[0]).value - (cells[1]).value;

            if (std::abs(diff) != target) {
                throw kenken::error::InvalidDifference{};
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
                throw kenken::error::InvalidQuotient{};
            }
        }

        // operation: multiplication
        if (op == Operation::Multiplication) {
            int product = 1; // may need to cast to long long for values above 12!

            for (const auto& cell : cells) {
                product *= cell.value;
            }

            if (product != target) {
                throw kenken::error::InvalidProduct{};
            }
        }
    }
};
