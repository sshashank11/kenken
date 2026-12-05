#pragma once

#include <vector>
#include <cstddef> // for std::size_t

#include "Cage.hpp"
#include "Difficulty.hpp"
#include "Cell.hpp"

// Strongly-typed puzzle sizes
enum class PuzzleSize : std::size_t {
    x3 = 3,
    x4 = 4,
    x5 = 5,
    x6 = 6,
    x7 = 7,
    x8 = 8,
    x9 = 9
};


class Grid {
public:
    explicit Grid(std::vector<Cage> cages, std::size_t size);

private:
    std::vector<Cage> cages_;
    std::size_t       size_;
};


class Puzzle {
public:
    explicit Puzzle(std::vector<Cage> cages, PuzzleSize size);

    // getter signatures for puzzle size and grid object
    std::size_t size() const { return static_cast<std::size_t>(size_); }
    const Grid& grid() const { return grid_; }

private:
    Grid       grid_;
    PuzzleSize size_;
};


// inline constructors for grid and puzzle

inline Grid::Grid(std::vector<Cage> cages, std::size_t size)
    : cages_(std::move(cages))
    , size_(size)
{
}


inline Puzzle::Puzzle(std::vector<Cage> cages, PuzzleSize size)
    : grid_(std::move(cages), static_cast<std::size_t>(size))
    , size_(size)
{
}
