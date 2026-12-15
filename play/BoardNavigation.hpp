#pragma once

#include <vector>

#include "../model/Cell.hpp"

namespace kenken::play {

struct Clue;
enum class Direction { Up, Down, Left, Right };

// Coordinates follow Grid: x is a row, y is a column.
class BoardNavigation {
public:
    BoardNavigation() = default;
    BoardNavigation(int size, const std::vector<Clue>& clues);

    int cageAt(CellRaw cell) const;
    CellRaw move(CellRaw from, Direction direction, bool jumpCage) const;

private:
    int size_ = 0;
    std::vector<int> cages_;
};

} // namespace kenken::play
