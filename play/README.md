# Generating playable puzzles

## Frontend mockups

Open [KenKen.html](mockups/KenKen.html) locally with the rest of the
`mockups` folder beside it. The interactive prototype includes 28 puzzles
and keeps demo results in browser storage. Try **Paste ID** with
`x5gXUTVCC2` to start a 5×5 replay. The C++ cache and SQLite log belong
to the application and are separate from this preview.

These screens use real boards and case-sensitive IDs from the C++ generator.
The times are examples. Use black (`#050706`) for the page, charcoal
(`#121814`) for the results panel and neon green (`#55FF73`) for digits,
actions and the clock. Keep the cage lines and clues pale mint for contrast.

Use [Azeret Mono](https://fonts.google.com/specimen/Azeret+Mono) throughout.
The [variable font](mockups/AzeretMono.woff2) and its [license](mockups/OFL.txt)
are included for offline use. Use weight 800 for the title, 700 for the clock,
600 for the board and keys, and 400–500 for times and IDs. Keep ligatures
off so individual characters in case-sensitive IDs stay distinct.

### Timed play

![6×6 Medium game with a selected cell, a running timer, recent solves and six number keys](mockups/playing.png)

Keep the board and results panel side by side. At the scale shown, the board is
408 px square, the gap is 22 px and the panel is 282 px wide. The number row
spans both columns. Draw heavy cage edges, thin internal lines and one clue in
the first cell of each cage in row order. Give the selected cell a neon green
inset outline and a darker green fill.

- Show only the digits from 1 through `session.size()` in the bottom row.
  Tapping a digit and typing it both set the selected cell. Keep erase,
  undo and redo on the [existing keyboard shortcuts](../user_solution/README.md#hooking-up-the-ui).
- Show the latest six completed attempts as `puzzle ID : MM:SS:mmm`, newest first.
  In these examples, **Recent solves** and **Best** use the selected size and
  difficulty. Compare elapsed durations numerically across all matching solves.
- The copy icon beside the current ID copies the exact ID for **Paste ID**.
  Show it once [the cache has saved the board](#replay-from-history).

### First game

![Blank 4×4 Easy puzzle with four keys and an empty results panel](mockups/first-game.png)

Start the timer when the board becomes playable. Leave the best time blank
with a dash until the first solve. A 5×5 board uses the same layout with five keys.

### Completion

![Solved 6×6 board with a stopped clock and the latest result highlighted in green](mockups/solved.png)

On the first successful solve, freeze the clock and disable editing. Log the
attempt once, put its ID and final time at the top of the panel, and refresh
**Best**. **Next puzzle** requests another board with the same settings.

### Play by ID

Use the [clipboard icon](mockups/paste-id.svg) with the label **Paste ID**.
Open the dialog with focus in the field. Allow typing and standard paste.
Read the clipboard only when the player presses the icon inside the field.
If clipboard access is denied, keep the field editable.

| Enter an ID | Saved puzzle found |
| --- | --- |
| ![Paste ID dialog with an empty input](mockups/paste-id.png) | ![A matching 5×5 Medium puzzle ready to play](mockups/found.png) |

Trim surrounding whitespace and preserve case. A valid ID starts with
`x4`, `x5` or `x6` followed by eight ASCII letters or digits. Use
[`cache.replay(id)`](#replay-from-history) to look up the board on this device.
Show its size and difficulty before switching. An ID from another device only
works if the same cache entry is available here.

| Missing ID | Fresh replay |
| --- | --- |
| ![An unknown ID leaves the game open and shows a message in the dialog](mockups/not-found.png) | ![Blank 5×5 replay with five keys and the previous result still visible](mockups/replay.png) |

Keep the original session and clock while the dialog is open. On a failed
lookup, show the error beside the field and let the player correct it. Close
or Escape returns to the original game. Only **Play puzzle** with a valid
match replaces the board, clears edits, updates the keys and starts a fresh clock.

![Two completions of x5gXUTVCC2, with the faster replay highlighted](mockups/replay-solved.png)

The original solve of `x5gXUTVCC2` took `01:38:254`. The replay took
`01:12:508`. Keep both attempts and show the faster time under **Best**.

### History

![Solve history listing puzzle ID, size, difficulty and time across all board sizes](mockups/history.png)

The single **History** button opens all completed attempts from SQLite,
including repeated IDs. Show the newest attempt first. **Back to puzzle**
restores the same session and selection. In this design, a running clock
continues while history is open. Each copy icon copies its row's puzzle ID
so the player can open **Paste ID** directly from History.

Viewing results only needs the log rows. For [replay from History](#replay-from-history),
use the saved [puzzle ID](../README.md#generating-puzzle-ids) and the attempt's difficulty.

### Narrow screens

Keep the board and number keys together. Move recent solves below the keys,
and keep **Paste ID** and **History** in the header.

<img src="mockups/mobile.png" alt="5×5 game on a phone with results below the keypad" width="350">

## Generation pool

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
  Each cell is a zero-based row and column. Read digits with `session.displayValueAt(x, y)`.
- Use [`session.answers()`](../user_solution/README.md) for `setValue(x, y, digit)`,
  `erase(x, y)` and `handleKey(key)`. Every session starts with blank cells and
  its own undo history.
- Call `session.isSolved()` to check completion. `session.mismatchedCells()`
  returns wrong and blank cells in row order.
- **R** clears all player entries in one undoable step and leaves the timer running.
- **G** requests confirmation. A second **G** within 1.5 seconds calls `session.giveUp()`,
  stops the timer and displays the generated digits. The original entries stay intact,
  editing ends and the attempt is excluded from solve history and best times.

## Replay from History

Keep one [`PuzzleCache`](PuzzleCache.hpp) per collection on the UI thread. Open
the same writable directory on each launch and back it up with the SQLite log.
Each file holds one board and reserves its case-sensitive ID, including any
collision adjustment. Use the cache as the sole ID generator for this collection.

```cpp
#include "play/PuzzleCache.hpp"

kenken::play::PuzzleCache cache{"data/puzzles"};

// For a generated board, save before showing its ID and starting the clock.
const auto id = cache.store(session);  // Bind this exact string to puzzle_log.puzzle_id.

// Later, for a 5×5 History row with difficulty converted to the engine enum.
if (auto fresh = cache.replay<PuzzleSize::x5>(row.puzzle_id, row.difficulty))
    screen.active = std::move(*fresh);
```

For any size, `cache.replay(id)` returns an optional variant of the three session
types. Use `std::visit` to open the matching screen. Omitting difficulty uses the
first saved label. Every replay has the original clues and solution, blank answers
and empty undo and redo stacks. A missing, malformed or wrong-size ID returns
`std::nullopt` so the current game can stay open. Handle storage or validation
exceptions separately. If saving fails, retry before logging the attempt.

## Timer and PuzzleLogger

[`main.cpp`](../main.cpp) implements this with [`AttemptTimer`](AttemptTimer.hpp)
and [`PuzzleLogger`](PuzzleLogger.hpp). The timer belongs to the active board, so
generating the next puzzle in the background never resets the current player's clock.

1. **Start on first playable display.** `timer.start()` runs once the new board is
   saved and shown. Queue and generation time are excluded. raylib redraws every
   frame on the UI thread and reads the elapsed time from `std::chrono::steady_clock`
   each time, so no refresh thread is needed and late frames cannot add drift.
2. **Finish once.** After every successful edit, undo or redo, the app checks
   `session.isSolved()`. `timer.finish()` returns `true` only the first time,
   and editing is disabled after that.
3. **Log the solve.** The saved ID and final time go to `PuzzleLogger::log` once.
   A replay reuses the matched ID. Every completed attempt inserts a new row.
   Copying, pasting, looking up an ID, starting or abandoning a game never adds a solve.

### SQLite record

Store one row per completed attempt. Bind the case-sensitive puzzle ID,
`session.size()`, the name of `session.getDifficulty()` and the elapsed time.

```sql
CREATE TABLE IF NOT EXISTS puzzle_log (
    attempt_id INTEGER PRIMARY KEY,
    puzzle_id  TEXT NOT NULL,
    size       INTEGER NOT NULL CHECK (size IN (4, 5, 6)),
    difficulty TEXT NOT NULL CHECK (difficulty IN ('Easy', 'Medium', 'Difficult')),
    time       TEXT NOT NULL
);
```

Format the duration as `MM:SS:mmm` with total minutes, two-digit seconds and
three-digit milliseconds. For example, 127,045 ms is `02:07:045`. Keep counting
minutes past 59 so a one-hour solve reads `60:00:000`.

Use the attempt key for ordering. A puzzle ID can appear more than once.
For History, read all rows in descending `attempt_id` order. For the side
panel, bind the active size and difficulty to the following query.

```sql
SELECT puzzle_id, time
FROM puzzle_log
WHERE size = ? AND difficulty = ?
ORDER BY attempt_id DESC
LIMIT 6;
```

`log.recent(size, difficulty)` runs this query. `log.best(size, difficulty)`
uses the same filters without the limit and compares durations in milliseconds. If a development database already uses the earlier four-column
schema, use SQLite's `rowid` for ordering until it is migrated. Running
`CREATE TABLE IF NOT EXISTS` alone leaves existing columns unchanged.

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
