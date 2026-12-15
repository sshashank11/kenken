#pragma once

#include <memory>
#include <optional>
#include <utility>

#include "Action.hpp"

namespace kenken::user {

// A doubly linked deque of edits. The cursor points to the last applied edit,
// or is empty when the next redo should start at the front.
class ActionHistory {
    struct Node {
        Action action;
        std::weak_ptr<Node> previous;
        std::shared_ptr<Node> next;

        explicit Node(Action action)
            : action(std::move(action))
        {
        }
    };

public:
    ActionHistory() = default;
    ActionHistory(const ActionHistory&) = delete;
    ActionHistory& operator=(const ActionHistory&) = delete;
    ActionHistory(ActionHistory&&) noexcept = default;

    ActionHistory& operator=(ActionHistory&& other) noexcept
    {
        if (this != &other) {
            clear();
            front_ = std::move(other.front_);
            back_ = std::move(other.back_);
            current_ = std::move(other.current_);
        }
        return *this;
    }

    ~ActionHistory() { clear(); }

    bool canUndo() const { return current_ != nullptr; }
    bool canRedo() const { return current_ != back_; }

    bool record(Action action)
    {
        if (action.cleared.empty() && action.before == action.after)
            return false;

        // Allocate first so a failed allocation leaves the redo path intact.
        auto node = std::make_shared<Node>(std::move(action));
        while (canRedo())
            popBack();

        node->previous = back_;
        if (back_)
            back_->next = node;
        else
            front_ = node;
        back_ = current_ = node;
        return true;
    }

    std::optional<Action> undo()
    {
        if (!canUndo())
            return std::nullopt;
        Action action = current_->action;
        current_ = current_->previous.lock();
        return action;
    }

    std::optional<Action> redo()
    {
        if (!canRedo())
            return std::nullopt;
        auto next = current_ ? current_->next : front_;
        Action action = next->action;
        current_ = std::move(next);
        return action;
    }

    void clear() noexcept
    {
        // Release from the front iteratively, even for very long sessions.
        current_.reset();
        back_.reset();
        while (front_)
            front_ = front_->next;
    }

private:
    std::shared_ptr<Node> front_;
    std::shared_ptr<Node> back_;
    std::shared_ptr<Node> current_;

    void popBack()
    {
        back_ = back_->previous.lock();
        if (back_)
            back_->next.reset();
        else
            front_.reset();
    }
};

} // namespace kenken::user
