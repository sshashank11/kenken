#pragma once

#include "../model/Cell.hpp"

namespace kenken::user {

enum class ActionType {
    Insert,
    Replace,
    Delete
};

struct Action {
    CellRaw loc;
    int before;
    int after;

    // Zero denotes a blank cell. The two values determine the kind of edit.
    ActionType type() const
    {
        if (before == 0)
            return ActionType::Insert;
        if (after == 0)
            return ActionType::Delete;
        return ActionType::Replace;
    }

    bool operator==(const Action&) const = default;
};

} // namespace kenken::user
