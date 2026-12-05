#pragma once

#include <vector>
#include <array>
#include <cstddef>
#include <utility>

#include "Cage.hpp"
#include "Difficulty.hpp"
#include "Cell.hpp"

// Strongly-typed puzzle sizes
enum class PuzzleSize : std::size_t {
    x4 = 4,
    x5 = 5,
    x6 = 6,
};


template <std::size_t N> class Grid {
public:
    explicit Grid(std::vector<Cage> cages);

    constexpr std::size_t size() const { return N; }

private:
    std::vector<Cage> cages_;
    std::array<std::array<int, N>, N> gridValues_{};
};


template <std::size_t N> class Puzzle {
public:
    explicit Puzzle(std::vector<Cage> cages);

    // getter signatures for puzzle size and grid object
    constexpr std::size_t size() const { return N; }
    const Grid<N>& grid() const { return grid_; }
    Grid<N>& grid() { return grid_; }

private:
    Grid<N> grid_;
};


template <std::size_t N>
inline Grid<N>::Grid(std::vector<Cage> cages)
    : cages_(std::move(cages))
{
    for (const auto& cage : cages_) {
        for (const auto& cell : cage.getCells()) {
            gridValues_[cell.loc.x][cell.loc.y] = cell.target;
        }
    }
}


template <std::size_t N>
inline Puzzle<N>::Puzzle(std::vector<Cage> cages)
    : grid_(std::move(cages))
{
}
