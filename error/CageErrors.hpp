#pragma once

#include <stdexcept>

namespace kenken::error {

struct EmptyCage : std::invalid_argument {
    EmptyCage() : std::invalid_argument("cage cannot be empty") {}
};

struct DuplicateCell : std::invalid_argument {
    DuplicateCell() : std::invalid_argument("cage cannot have duplicate cells") {}
};

struct DisconnectedCage : std::invalid_argument {
    DisconnectedCage() : std::invalid_argument("cage must be connected") {}
};

struct InvalidCageSize : std::invalid_argument {
    InvalidCageSize()
        : std::invalid_argument("subtraction and division cages must contain exactly two cells")
    {
    }
};

struct InvalidSum : std::invalid_argument {
    InvalidSum() : std::invalid_argument("cage values must add up to the target") {}
};

struct InvalidDifference : std::invalid_argument {
    InvalidDifference() : std::invalid_argument("cage values must subtract to target") {}
};

struct InvalidQuotient : std::invalid_argument {
    InvalidQuotient() : std::invalid_argument("cage values must divide evenly to the target") {}
};

struct InvalidProduct : std::invalid_argument {
    InvalidProduct() : std::invalid_argument("cage values must multiply to target") {}
};

} // namespace kenken::error
