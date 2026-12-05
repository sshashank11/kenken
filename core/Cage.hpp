#pragma once

#include <vector>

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
    Cage(std::vector<Cell> cells, int target, Operation op);

private:
};
