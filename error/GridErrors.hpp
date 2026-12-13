#pragma once

#include <cstddef>
#include <format>
#include <stdexcept>

namespace kenken::error {

struct CoordinateOutOfBounds : std::invalid_argument {
    CoordinateOutOfBounds(int x, int y, std::size_t size)
        : std::invalid_argument(std::format("cell ({}, {}) is outside the {}x{} grid",
                                            x, y, size, size))
    {
    }
};

struct DuplicateGridCell : std::invalid_argument {
    DuplicateGridCell(int x, int y)
        : std::invalid_argument(std::format("grid contains duplicate cell ({}, {})", x, y))
    {
    }
};

struct IncompleteGrid : std::invalid_argument {
    IncompleteGrid(std::size_t occupied, std::size_t expected)
        : std::invalid_argument(std::format("grid covers only {} of {} cells", occupied, expected))
    {
    }
};

struct CellValueOutOfRange : std::invalid_argument {
    CellValueOutOfRange(int x, int y, int value, std::size_t size)
        : std::invalid_argument(std::format("cell ({}, {}) has value {} outside the range 1 to {}",
                                            x, y, value, size))
    {
    }
};

struct DuplicateRowValue : std::invalid_argument {
    DuplicateRowValue(std::size_t row, int value)
        : std::invalid_argument(std::format("row {} contains duplicate value {}", row, value))
    {
    }
};

struct DuplicateColumnValue : std::invalid_argument {
    DuplicateColumnValue(std::size_t column, int value)
        : std::invalid_argument(std::format("column {} contains duplicate value {}", column, value))
    {
    }
};

} // namespace kenken::error
