#pragma once

#include "../error/GridErrors.hpp"
#include "../model/PuzzleSize.hpp"
#include "../model/Cell.hpp"
#include "../model/Cage.hpp"

#include <array>
#include <cstddef>
#include <unordered_set>
#include <vector>

template <PuzzleSize S> class GridValidator {
    static constexpr std::size_t N = static_cast<std::size_t>(S);
    using GridValues = std::array<std::array<int, N>, N>;

public:
    void validateDefinition(const std::vector<Cage>& cages) const
    {
        validateCoordinateBounds(cages);
        validateGridCoverage(cages);
        validateCellValues(cages);

        const GridValues values = buildGridValues(cages);
        validateRowUniqueness(values);
        validateColumnUniqueness(values);
    }

private:
    void validateCoordinateBounds(const std::vector<Cage>& cages) const
    {
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (cell.loc.x < 0 || cell.loc.y < 0 || static_cast<std::size_t>(cell.loc.x) >= N ||
                    static_cast<std::size_t>(cell.loc.y) >= N) {
                    throw kenken::error::CoordinateOutOfBounds{cell.loc.x, cell.loc.y, N};
                }
            }
        }
    }

    void validateGridCoverage(const std::vector<Cage>& cages) const
    {
        std::unordered_set<CellRaw, CellRawHash> rawCells;

        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (!rawCells.insert(cell.loc).second) {
                    throw kenken::error::DuplicateGridCell{cell.loc.x, cell.loc.y};
                }
            }
        }

        if (rawCells.size() != N * N) {
            throw kenken::error::IncompleteGrid{rawCells.size(), N * N};
        }
    }

    void validateCellValues(const std::vector<Cage>& cages) const
    {
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                if (cell.value < 1 || static_cast<std::size_t>(cell.value) > N) {
                    throw kenken::error::CellValueOutOfRange{cell.loc.x, cell.loc.y, cell.value, N};
                }
            }
        }
    }

    GridValues buildGridValues(const std::vector<Cage>& cages) const
    {
        GridValues values{};
        for (const Cage& cage : cages) {
            for (const Cell& cell : cage.getCells()) {
                values[cell.loc.x][cell.loc.y] = cell.value;
            }
        }

        return values;
    }

    void validateRowUniqueness(const GridValues& values) const
    {
        for (std::size_t row = 0; row < N; ++row) {
            std::unordered_set<int> seen;
            for (int value : values[row]) {
                if (!seen.insert(value).second) {
                    throw kenken::error::DuplicateRowValue{row, value};
                }
            }
        }
    }

    void validateColumnUniqueness(const GridValues& values) const
    {
        for (std::size_t column = 0; column < N; ++column) {
            std::unordered_set<int> seen;
            for (const auto& row : values) {
                const int value = row[column];
                if (!seen.insert(value).second) {
                    throw kenken::error::DuplicateColumnValue{column, value};
                }
            }
        }
    }
};
