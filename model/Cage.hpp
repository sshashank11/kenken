#pragma once

#include <vector>
#include <utility> //std::move and std::pair

#include "Cell.hpp"
#include "Operation.hpp"

class Cage {
public:
    // Validate cells explicitly with CageValidator before using the cage in a grid.
    Cage(std::vector<Cell> cells, int target, Operation op)
        : cells_(std::move(cells))
        , target_(target)
        , op_(op)
    {
    }

    const std::vector<Cell>& getCells() const { return cells_; }
    Operation getOperation() const { return op_; }
    const int& getTarget() const { return target_; }

private:
    std::vector<Cell> cells_;
    int target_;
    Operation op_;
};
