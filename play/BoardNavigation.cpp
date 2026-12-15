#include "BoardNavigation.hpp"

#include <stdexcept>

#include "Session.hpp"

namespace kenken::play {

BoardNavigation::BoardNavigation(int size, const std::vector<Clue>& clues)
    : size_(size)
{
    if (size < 4 || size > 6)
        throw std::invalid_argument("Unsupported board size");
    cages_.assign(size * size, -1);
    for (std::size_t index = 0; index < clues.size(); ++index) {
        for (const auto cell : clues[index].cells) {
            if (cageAt(cell) != -1)
                throw std::invalid_argument("Overlapping cages");
            cages_[cell.x * size_ + cell.y] = static_cast<int>(index);
        }
    }
    for (const int cage : cages_)
        if (cage == -1)
            throw std::invalid_argument("Missing cage");
}

int BoardNavigation::cageAt(CellRaw cell) const
{
    if (cell.x < 0 || cell.y < 0 || cell.x >= size_ || cell.y >= size_)
        throw std::out_of_range("Cell outside board");
    return cages_[cell.x * size_ + cell.y];
}

CellRaw BoardNavigation::move(CellRaw from, Direction direction, bool jumpCage) const
{
    const int start = cageAt(from);
    CellRaw next = from;
    do {
        switch (direction) {
        case Direction::Up:    --next.x; break;
        case Direction::Down:  ++next.x; break;
        case Direction::Left:  --next.y; break;
        case Direction::Right: ++next.y; break;
        }
        // A jump with no neighbouring cage leaves the cursor where it started.
        if (next.x < 0 || next.y < 0 || next.x >= size_ || next.y >= size_)
            return from;
    } while (jumpCage && cageAt(next) == start);
    return next;
}

} // namespace kenken::play
