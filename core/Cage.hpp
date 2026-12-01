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
        Cage(std::vector<Cell> cells, Operation op, int target); 

    private: 
        std::vector<Cell> cells_; 
        Operation op_; 
        int target_; 
};
