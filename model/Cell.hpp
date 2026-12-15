#pragma once

#include <cstddef>
#include <functional>


struct CellRaw {
    int x;
    int y;

    bool operator==(const CellRaw&) const = default;
};

// custom hash for raw coords
struct CellRawHash {
    std::size_t operator()(const CellRaw& cell) const noexcept
    {
        const auto hx = std::hash<int>{}(cell.x);
        const auto hy = std::hash<int>{}(cell.y);

        return hx ^ (hy + std::size_t{0x9e3779b9} + (hx << 6) + (hx >> 2));
    }
};

struct Cell {
    CellRaw loc;
    int value;

    bool operator==(const Cell&) const = default;
};
