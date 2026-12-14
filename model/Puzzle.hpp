#pragma once

#include <vector>
#include <array>
#include <cstddef>
#include <utility>
#include <stdexcept>

#include "Cage.hpp"
#include "Difficulty.hpp"
#include "Cell.hpp"
#include "PuzzleSize.hpp"


template <PuzzleSize S> class Grid {
    static constexpr std::size_t N = static_cast<std::size_t>(S);

public:
    explicit Grid(std::vector<Cage> cages);

    constexpr std::size_t size() const { return N; }

    const std::vector<Cage>& cages() const { return cages_; }

    bool inBounds(std::size_t x, std::size_t y) const;

    int valueAt(std::size_t x, std::size_t y) const;

    bool operator==(const std::array<std::array<int, N>, N>& reference) const;

    std::vector<CellRaw> mismatchedCells(const std::array<std::array<int, N>, N>& reference) const;

private:
    std::vector<Cage> cages_;
    std::array<std::array<int, N>, N> solutionValues_{};
};

template <PuzzleSize S> class Puzzle {
public:
    explicit Puzzle(std::vector<Cage> cages, Difficulty d);

    // getter signatures for puzzle size and grid object
    constexpr std::size_t size() const { return static_cast<std::size_t>(S); }
    const Grid<S>& grid() const { return grid_; }

    const Difficulty getDifficulty() const { return d_; }

private:
    Grid<S> grid_;
    Difficulty d_;
};

// inline constructors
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
inline Puzzle<S>::Puzzle(std::vector<Cage> cages, Difficulty d)
    : grid_(std::move(cages))
    , d_(d)
{
}

// validation and getter methods
template <PuzzleSize S> bool Grid<S>::inBounds(std::size_t x, std::size_t y) const
{
    return (x < Grid::N) && (y < Grid::N);
}

template <PuzzleSize S> int Grid<S>::valueAt(std::size_t x, std::size_t y) const
{
    if (!inBounds(x, y))
        throw std::out_of_range("Grid cords are not in range");
    return solutionValues_[x][y];
}


// overload operator for grid comparison
template <PuzzleSize S>
bool Grid<S>::operator==(const std::array<std::array<int, N>, Grid::N>& reference) const
{
    return solutionValues_ == reference;
}

template <PuzzleSize S>
std::vector<CellRaw> Grid<S>::mismatchedCells(const std::array<std::array<int, N>, N>& reference) const
{
    std::vector<CellRaw> mismatches;
    for (std::size_t x = 0; x < N; ++x) {
        for (std::size_t y = 0; y < N; ++y) {
            if (reference[x][y] != solutionValues_[x][y]) {
                mismatches.push_back({static_cast<int>(x), static_cast<int>(y)});
            }
        }
    }
    return mismatches;
}
