#pragma once

#include <cstddef>
#include <format>
#include <string>
#include <stdexcept>

namespace kenken::error {

struct EmptyCage : std::invalid_argument {
    EmptyCage(const std::string& operation, int target)
        : std::invalid_argument(std::format("{} cage with target {} cannot be empty",
                                            operation, target))
    {
    }
};

struct DuplicateCell : std::invalid_argument {
    DuplicateCell(int x, int y)
        : std::invalid_argument(std::format("cage contains duplicate cell ({}, {})", x, y))
    {
    }
};

struct DisconnectedCage : std::invalid_argument {
    DisconnectedCage(int x, int y, std::size_t reached, std::size_t total)
        : std::invalid_argument(std::format(
              "disconnected cage. From ({}, {}), only {} of {} cells are reachable",
              x, y, reached, total))
    {
    }
};

struct InvalidCageSize : std::invalid_argument {
    InvalidCageSize(const std::string& operation, std::size_t size)
        : std::invalid_argument(std::format("cage size ({}) invalid given operation ({})",
                                            size, operation))
    {
    }
};

struct InvalidSum : std::invalid_argument {
    InvalidSum(int sum, int target)
        : std::invalid_argument(std::format("sum ({}) does not match target ({})", sum, target))
    {
    }
};

struct InvalidDifference : std::invalid_argument {
    InvalidDifference(int difference, int target)
        : std::invalid_argument(std::format("absolute difference ({}) does not match target ({})",
                                            difference, target))
    {
    }
};

struct InvalidSingleCell : std::invalid_argument {
    InvalidSingleCell(int value, int target)
        : std::invalid_argument(std::format("cell value ({}) does not match target value ({})",
                                            value, target))
    {
    }
};

struct InvalidQuotient : std::invalid_argument {
    InvalidQuotient(int dividend, int divisor, int target)
        : std::invalid_argument(message(dividend, divisor, target))
    {
    }

private:
    static std::string message(int dividend, int divisor, int target)
    {
        if (divisor == 0) {
            return std::format("cannot divide {} by zero for target ({})", dividend, target);
        }
        return std::format("{} / {} gives quotient {} and remainder {}. Expected {} with no remainder",
                           dividend, divisor, dividend / divisor, dividend % divisor, target);
    }
};

struct InvalidProduct : std::invalid_argument {
    InvalidProduct(int product, int target)
        : std::invalid_argument(std::format("product ({}) does not match target ({})",
                                            product, target))
    {
    }
};

} // namespace kenken::error
