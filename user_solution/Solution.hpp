#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "../error/GridErrors.hpp"
#include "../model/PuzzleSize.hpp"
#include "ActionHistory.hpp"

namespace kenken::user {

template <PuzzleSize S> class Solution {
    static constexpr std::size_t N = static_cast<std::size_t>(S);

public:
    using Values = std::array<std::array<int, N>, N>;

    constexpr std::size_t size() const { return N; }
    const Values& values() const { return values_; }

    int valueAt(int x, int y) const
    {
        if (x < 0 || y < 0 || static_cast<std::size_t>(x) >= N || static_cast<std::size_t>(y) >= N)
            throw error::CoordinateOutOfBounds{x, y, N};
        return values_[x][y];
    }

    // Inserting into a filled cell replaces its digit in one undoable step.
    std::optional<Action> setValue(int x, int y, int value)
    {
        if (value < 1 || static_cast<std::size_t>(value) > N)
            throw error::CellValueOutOfRange{x, y, value, N};
        return edit(x, y, value);
    }

    std::optional<Action> erase(int x, int y) { return edit(x, y, 0); }

    std::optional<Action> reset()
    {
        Action action{};
        for (int x = 0; x < static_cast<int>(N); ++x)
            for (int y = 0; y < static_cast<int>(N); ++y)
                if (values_[x][y] != 0)
                    action.cleared.push_back({{x, y}, values_[x][y]});
        if (!history_.record(action))
            return std::nullopt;
        values_ = {};
        return action;
    }

    bool canUndo() const { return history_.canUndo(); }
    bool canRedo() const { return history_.canRedo(); }

    // Both directions return the original edit so the UI can redraw affected cells.
    std::optional<Action> undo()
    {
        auto action = history_.undo();
        if (!action)
            return std::nullopt;
        if (action->type() == ActionType::Reset) {
            for (const Cell& cell : action->cleared)
                values_[cell.loc.x][cell.loc.y] = cell.value;
        } else {
            values_[action->loc.x][action->loc.y] = action->before;
        }
        return action;
    }

    std::optional<Action> redo()
    {
        auto action = history_.redo();
        if (!action)
            return std::nullopt;
        if (action->type() == ActionType::Reset)
            values_ = {};
        else
            values_[action->loc.x][action->loc.y] = action->after;
        return action;
    }

    std::optional<Action> handleKey(char key)
    {
        switch (key) {
        case 'r':
        case 'R':
            return reset();
        case 'z':
        case 'Z':
            return undo();
        case 'y':
        case 'Y':
            return redo();
        default:
            return std::nullopt;
        }
    }

private:
    Values values_{};
    ActionHistory history_;

    std::optional<Action> edit(int x, int y, int value)
    {
        const Action action{{x, y}, valueAt(x, y), value};
        if (!history_.record(action))
            return std::nullopt;
        values_[x][y] = value;
        return action;
    }
};

} // namespace kenken::user
