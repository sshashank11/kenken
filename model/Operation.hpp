#pragma once

#include <string>

enum class Operation {
    None,
    Addition,
    Subtraction,
    Multiplication,
    Division
};

inline std::string operationToString(Operation op)
{
    switch (op) {
    case Operation::None:
        return "None";
    case Operation::Addition:
        return "Addition";
    case Operation::Subtraction:
        return "Subtraction";
    case Operation::Multiplication:
        return "Multiplication";
    case Operation::Division:
        return "Division";
    }

    return "Unknown";
}
