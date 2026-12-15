#pragma once

#include <vector>

#include "../model/Cell.hpp"

namespace kenken::user {

enum class ActionType {
    Insert,
    Replace,
    Delete,
    Reset
};

struct Action {
    CellRaw loc;
    int before;
    int after;
    // A reset stores all the digits that one undo will restore.
    std::vector<Cell> cleared{};

    // Zero denotes a blank cell. The two values determine the kind of edit.
    ActionType type() const
    {
        if (!cleared.empty())
            return ActionType::Reset;
        if (before == 0)
            return ActionType::Insert;
        if (after == 0)
            return ActionType::Delete;
        return ActionType::Replace;
    }

    bool operator==(const Action&) const = default;
};

} // namespace kenken::user
