#pragma once

#include <vector>
#include "Cage.hpp"
#include "Difficulty.hpp"
#include "Cell.hpp"




class Puzzle {
    public: 
        Puzzle(std::vector<Cage> cages, Difficulty d,  size_t size); 

    private: 
        std::vector<Cage> cages_; 
        Difficulty d_; 
        size_t size_; 

}; 