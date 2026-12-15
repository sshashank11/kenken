# Player answers and undo history

Keep one [`kenken::user::Solution<S>`](Solution.hpp) per active puzzle. It starts
blank, has its own edit history, and never reads the generated answer. As in
[`Grid<S>`](../model/Puzzle.hpp), `x` is the zero-based row and `y` is the
zero-based column. Render a value of `0` as an empty cell.

## Hooking up the UI

```cpp
#include "user_solution/Solution.hpp"

using Answers = kenken::user::Solution<PuzzleSize::x5>;

void onHistoryKey(Answers& answers, char key, auto redrawCell)
{
    if (auto change = answers.handleKey(key)) {
        if (change->type() == kenken::user::ActionType::Reset) {
            for (const auto& cell : change->cleared) {
                const auto [x, y] = cell.loc;
                redrawCell(x, y, answers.valueAt(x, y));
            }
            return;
        }
        const auto [x, y] = change->loc;
        redrawCell(x, y, answers.valueAt(x, y));
    }
}
```

| Input | Call | Result |
| --- | --- | --- |
| Digit from 1 through the board size | `answers.setValue(x, y, digit)` | Insert a digit or replace the old one in a single step |
| Backspace or Delete | `answers.erase(x, y)` | Clear the selected cell |
| R or r | `answers.handleKey(key)` or `answers.reset()` | Clear all entries in one undoable step |
| Z or z | `answers.handleKey(key)` or `answers.undo()` | Restore the previous value |
| Y or y | `answers.handleKey(key)` or `answers.redo()` | Reapply the next edit |

Use `canUndo()` and `canRedo()` to enable or disable buttons. Each call in the
table returns an optional [`Action`](Action.hpp). For single-cell edits, `loc`, `before`, `after`
and `type()` describe the original edit, even during undo. Read `valueAt(x, y)`
for the digit to display after either direction. A reset stores all previously
filled cells in `cleared`. Resetting a blank board preserves the redo path.

After a change, check the active session for completion. The
[frontend timer and PuzzleLogger](../play/README.md#timer-and-puzzlelogger)
describes when to stop the clock and save the solve in SQLite.

An unchanged cell, an unrelated key or reaching the end of history returns
`std::nullopt`. Only a new edit after undo discards the remaining redo steps.
Out-of-bounds coordinates and invalid digits throw
[`CoordinateOutOfBounds` or `CellValueOutOfRange`](../error/GridErrors.hpp)
without changing the board or history. Players can enter a wrong digit or repeat
one in a row while working.

## Checking an answer

The read-only array from `values()` works with the existing grid comparisons.
Blank cells count as mismatches.

```cpp
const bool solved = puzzle.grid() == answers.values();
const auto mistakes = puzzle.grid().mismatchedCells(answers.values());
```

[`ActionHistory`](ActionHistory.hpp) stores one node per edit. Each node owns
its successor through a `std::shared_ptr` and links back through a
`std::weak_ptr` to avoid ownership cycles. Undo and redo move the cursor in
constant time. Reset scans the board and undoing a reset restores each cleared
digit. Each new edit drops any remaining redo nodes. Destruction releases the
chain iteratively.
