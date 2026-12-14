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

## Timer and PuzzleLogger

**Frontend TODO** — Add a timer for every attempt and a SQLite `PuzzleLogger`.
Keep the timer with the active board so generating the next puzzle in the
background never resets the current player's clock.

1. **Identify the puzzle.** `Session` keeps the puzzle private and currently has
   no ID accessor. Add a method that calls `ids.generate(puzzle_)` internally
   and returns just the ID. Use one [`PuzzleIdGenerator`](../puzzle_id/PuzzleIdGenerator.hpp)
   per collection on the UI thread after `pending.get()`. Keep the ID with the
   attempt for logging.
2. **Start on first playable display.** Record `std::chrono::steady_clock::now()`
   when the player can first enter a digit. Exclude queue and generation time.
   Use a `std::jthread` to request periodic redraws through the UI event queue.
   Keep edits and clock state on the UI thread. Compute elapsed time from the
   clock on each redraw so delayed updates cannot add drift.
3. **Finish once.** After every successful edit, undo or redo, check
   `session.isSolved()`. On the first solve, capture the finish time immediately,
   mark the attempt complete and call `PuzzleLogger` once. Stop and join the
   refresh thread on completion or when leaving the board. A replay starts a
   fresh timer and gets its own row, even for the same puzzle ID.

### SQLite record

Store one row per completed attempt. Bind the case-sensitive puzzle ID,
`session.size()`, the name of `session.getDifficulty()` and the elapsed time.

```sql
CREATE TABLE IF NOT EXISTS puzzle_log (
    puzzle_id  TEXT NOT NULL,
    size       INTEGER NOT NULL CHECK (size IN (4, 5, 6)),
    difficulty TEXT NOT NULL CHECK (difficulty IN ('Easy', 'Medium', 'Difficult')),
    time       TEXT NOT NULL
);
```

Format the duration as `MM:SS:mmm` with total minutes, two-digit seconds and
three-digit milliseconds. For example, 127,045 ms is `02:07:045`. Keep counting
minutes past 59 so a one-hour solve reads `60:00:000`.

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
