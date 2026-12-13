#pragma once

#include <string>
#include <stdexcept>

namespace kenken::error {

struct EmptyCage : std::invalid_argument {
    EmptyCage()
        : std::invalid_argument("cage cannot be empty")
    {
    }
};

struct DuplicateCell : std::invalid_argument {
    DuplicateCell()
        : std::invalid_argument("cage cannot have duplicate cells")
    {
    }
};

struct DisconnectedCage : std::invalid_argument {
    DisconnectedCage()
        : std::invalid_argument("cage is not connected ")
    {
    }
};

struct InvalidCageSize : std::invalid_argument {
    InvalidCageSize(const std::string& operation, const int& size)
        : std::invalid_argument("cage size (" + std::to_string(size) +
                                ") invalid given operation (" + operation + ") ")
    {
    }
};

struct InvalidSum : std::invalid_argument {
    InvalidSum()
        : std::invalid_argument("cage values must add up to the target")
    {
    }
};

struct InvalidDifference : std::invalid_argument {
    InvalidDifference()
        : std::invalid_argument("cage values must subtract to target")
    {
    }
};

struct InvalidSingleCell : std::invalid_argument {
    InvalidSingleCell(const int value, const int trueValue)
        : std::invalid_argument("cell value (" + std::to_string(value) +
                                ") does not match target value (" + std::to_string(trueValue) +
                                ") ")
    {
    }
};

struct InvalidQuotient : std::invalid_argument {
    InvalidQuotient()
        : std::invalid_argument("cage values must divide evenly to the target")
    {
    }
};

struct InvalidProduct : std::invalid_argument {
    InvalidProduct()
        : std::invalid_argument("cage values must multiply to target")
    {
    }
};

} // namespace kenken::error
