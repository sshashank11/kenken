#pragma once

#include <vector>
#include <utility>

#include "Cell.hpp"

enum class Operation {
    None,
    Addition,
    Subtraction,
    Multiplication,
    Division
};

class Cage {
public:
    Cage(std::vector<Cell> cells, int target, Operation op)
        : cells_(std::move(cells))
        , target_(target)
        , op_(op)
    {
    }

private:
    std::vector<Cell> cells_;
    int target_;
    Operation op_;
};
