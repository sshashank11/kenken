#pragma once

#include <vector>
#include <array>
#include <cstddef>
#include <utility>
#include <stdexcept>

#include "Cage.hpp"
#include "Difficulty.hpp"
#include "Cell.hpp"

// Strongly-typed puzzle sizes
enum class PuzzleSize : std::size_t {
    x4 = 4,
    x5 = 5,
    x6 = 6,
};


template <PuzzleSize S> class Grid {
public:
    explicit Grid(std::vector<Cage> cages);
    constexpr std::size_t size() const { return N; }
    bool inBounds(std::size_t x, std::size_t y) const;
    int valueAt(std::size_t x, std::size_t y) const;

private:
    static constexpr std::size_t N = static_cast<std::size_t>(S);
    std::vector<Cage> cages_;
    std::array<std::array<int, N>, N> solutionValues_{};
};


template <PuzzleSize S> class Puzzle {
public:
    explicit Puzzle(std::vector<Cage> cages);

    // getter signatures for puzzle size and grid object
    constexpr std::size_t size() const { return static_cast<std::size_t>(S); }
    const Grid<S>& grid() const { return grid_; }
    Grid<S>& grid() { return grid_; }

private:
    Grid<S> grid_;
};


template <PuzzleSize S>
inline Grid<S>::Grid(std::vector<Cage> cages)
    : cages_(std::move(cages))
{
    for (const auto& cage : cages_) {
        for (const auto& cell : cage.getCells()) {
            solutionValues_[cell.loc.x][cell.loc.y] = cell.value;
        }
    }
}


template <PuzzleSize S>
inline Puzzle<S>::Puzzle(std::vector<Cage> cages)
    : grid_(std::move(cages))
{
}


template <PuzzleSize S> bool Grid<S>::inBounds(std::size_t x, std::size_t y) const
{
    return (x < Grid::N) && (y < Grid::N);
}
// getter method for value lookup
template <PuzzleSize S> int Grid<S>::valueAt(std::size_t x, std::size_t y) const
{
    if (!inBounds(x, y))
        throw std::out_of_range("Grid cords are not in range");
    return solutionValues_[x][y];
}
