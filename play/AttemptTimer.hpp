#pragma once

#include <chrono>
#include <optional>

namespace kenken::play {

// One clock per attempt. Elapsed time is read from the clock, so late redraws never drift.
class AttemptTimer {
public:
    using Clock = std::chrono::steady_clock;

    // Call when the player can first enter a digit, not when generation starts.
    void start(Clock::time_point now = Clock::now())
    {
        start_ = now;
        finish_.reset();
    }

    // Only the first call stops the clock. Returns true when this call stopped it.
    bool finish(Clock::time_point now = Clock::now())
    {
        if (!start_ || finish_)
            return false;
        finish_ = now;
        return true;
    }

    bool running() const { return start_ && !finish_; }
    bool finished() const { return finish_.has_value(); }

    std::chrono::milliseconds elapsed(Clock::time_point now = Clock::now()) const
    {
        if (!start_)
            return {};
        return std::chrono::duration_cast<std::chrono::milliseconds>(finish_.value_or(now) - *start_);
    }

private:
    std::optional<Clock::time_point> start_;
    std::optional<Clock::time_point> finish_;
};

} // namespace kenken::play
