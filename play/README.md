# Generating playable puzzles

Keep one [`GenerationPool`](GenerationPool.hpp) alive across puzzle changes.
The first constructor argument sets the number of worker threads. The second
sets how many requests can wait in the queue, excluding work already running.
Both must be positive. Compile with C++20 and thread support (`-pthread` on g++).

## Request a puzzle from the UI

A single pool can serve 4×4, 5×5 and 6×6 requests at the same time. Choose
`PuzzleSize` in the template and pass the player's `Difficulty` at runtime.
The pool calls the existing [easy](../generator/GeneratorEasy.hpp),
[medium](../generator/GeneratorMedium.hpp) or
[difficult](../generator/GeneratorDifficult.hpp) generator.

```cpp
#include "play/GenerationPool.hpp"
#include <chrono>
#include <future>
#include <optional>
#include <utility>

using Board = kenken::play::Session<PuzzleSize::x5>;

struct PuzzleScreen {
    kenken::play::GenerationPool pool{4, 8};
    std::future<Board> pending;
    std::optional<Board> active;

    bool request(Difficulty level)
    {
        if (pending.valid())
            return false;
        auto ticket = pool.trySubmit<PuzzleSize::x5>(level);
        if (!ticket)
            return false;
        pending = std::move(*ticket);
        return true;
    }

    bool update()
    {
        using namespace std::chrono_literals;
        if (!pending.valid() || pending.wait_for(0ms) != std::future_status::ready)
            return false;
        active = pending.get();
        return true;
    }
};
```

Call `request(level)` when the player chooses a puzzle. In this example, a
`false` result means a request is pending or the queue is full. Keep drawing
the current board and call `update()` once per frame. When it returns `true`,
render the new board. Catch generation errors from `update()` to offer a retry.
To prepare several boards in parallel, keep one future per request and submit
them all before waiting for any result.

## Play a session

- Draw each `session.clues()` entry using its `cells`, `target` and `operation`.
  Each cell is a zero-based row and column. The generated digits stay private.
- Use [`session.answers()`](../user_solution/README.md) for `setValue(x, y, digit)`,
  `erase(x, y)` and `handleKey(key)`. Every session starts with blank cells and
  its own undo history.
- Call `session.isSolved()` to check completion. `session.mismatchedCells()`
  returns wrong and blank cells in row order.

## Queue and lifetime

`trySubmit` returns an empty optional when the queue is full. For batch work,
`submit` waits for a queue slot if necessary. Both return results through
futures. An exception from generation reaches the caller through `get()`.
Pass a seed as the second argument to either call for reproducible puzzles
with the same standard library. Unseeded requests use a separate random engine
on each worker.

The [worker pool](WorkerPool.hpp) takes jobs in FIFO order and releases the
queue lock before generating. Jobs can finish in any order. After `get()`,
the caller owns the session and can keep playing after the pool is gone.

`close()` wakes waiting producers and lets accepted work finish. Later submissions
throw `std::logic_error`. If other threads submit work, close the pool and join
those producers before destroying it. Destruction waits for the workers to
finish, so keep the pool alive between frames.
