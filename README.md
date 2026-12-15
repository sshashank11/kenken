# KenKen

Fill an **N × N** grid with the digits **1 through N**, using each digit once in every row and column. Each group of connected cells is a *cage*. Its digits must combine to reach the printed target. For example, a two-cell `7+` cage on a 4×4 board must contain 3 and 4. The row and column constraints determine their order.

The [C++20 engine](#architecture) generates 4×4, 5×5 and 6×6 puzzles at three difficulty levels. Each puzzle has exactly one solution. The [raylib desktop game](main.cpp) starts with a **4×4 Easy puzzle**. You can change the size and difficulty, track your best times and [replay a saved board](#timer-history-and-replay). The [terminal game](#terminal-controls) uses the same engine and solve history.

## Build and play

### Run with Make on Linux or WSL

Use x86-64 Linux or WSL with GNU Make, a C/C++ toolchain with C++20 `<format>` support, Python 3, `tar` and either `curl` or `wget`. These commands were tested with GCC 13 on Ubuntu 24.04.

Start in the folder containing your clone. Skip the first line if you're already in the folder with the [Makefile](Makefile).

```sh
cd kenken
bash SETUP_ONCE.sh
make run
```

[SETUP_ONCE.sh](SETUP_ONCE.sh) downloads and verifies raylib 5.5 and CxxTest. It also builds SQLite locally if the system headers are missing. Run it once, then use `make run` to rebuild changed files and start the game.

With a graphical display, the game opens a window. On Linux, including WSL, it automatically starts in the terminal if `DISPLAY` is unset or empty. You can also choose terminal mode explicitly.

| Command | When to use it |
| --- | --- |
| `make` or `make exe` | Build `bin/main` without launching it. |
| `./bin/main` | Play the current build without recompiling. |
| `./bin/main --terminal` | Play one 4×4 Easy puzzle in the terminal. |
| `make test` | Run the [CxxTest suites](#tests). |
| `make clean` | Remove the Make build outputs. Dependencies, saved boards and solve history stay in place. |

On **macOS**, the same setup script uses Homebrew to install raylib and SQLite. Use `make run` with a C++20 toolchain. [Tests](#tests) need a separate CxxTest checkout.

### Run on Windows without WSL

Put MSYS2 UCRT64 GCC (`gcc` and `g++`) on your `PATH`. Run these commands in PowerShell from the repository root.

```powershell
.\build-windows.ps1
.\bin\KenKen.exe
```

[build-windows.ps1](build-windows.ps1) downloads and verifies raylib and SQLite in `.deps/windows/`, then builds the desktop executable. You can also double-click `bin\KenKen.exe` to play.

### Desktop controls

A bright outline marks the selected cell. Shading shows the rest of its cage, as in this [desktop mockup](play/mockups/playing.png). Start with a single-cell cage if you see one. Its printed number is the digit to enter.

| Desktop input | Result |
| --- | --- |
| Click a cell or press an arrow key | Select a cell. |
| Shift + arrow | Jump to the first cell of the next cage in that direction. |
| `1` through the board size, or an on-screen digit | Enter or replace a digit. |
| Backspace or Delete | Erase the selected cell. |
| `Z` / `Y` | Undo or redo one action. |
| `R` | Clear all entries in one undoable step. The clock keeps running. |
| Press `G` twice within 1.5 seconds | Reveal the solution and end the attempt without recording a solve. |
| `N` | Request a new board at the current settings. After a solve or reveal, you can also click **Next puzzle**. |
| Click the size or difficulty above the board | Cycle to the next setting and generate a new puzzle. |

### Terminal controls

At the `>` prompt, type a command and press Enter. Matching letters mark cells in the same cage. In `B:.`, the dot means the cell is empty. Look below the board for cage B's clue.

| Terminal input | Result |
| --- | --- |
| `1 2 3` | Put 3 in row 1, column 2. Both coordinates start at 1. |
| `1 2 0` | Erase that cell. |
| `z` / `y` | Undo or redo one action. |
| `r` | Clear the board in one undoable step. |
| `gg` or two consecutive `g` commands | Reveal the solution and exit without recording a solve. |
| `q` or `quit` | Quit. |

### Timer, history and replay

The [timer](play/AttemptTimer.hpp) starts when the board is ready and stops when you solve the puzzle or give up. Both interfaces report solve times in minutes, seconds and milliseconds, such as `02:07:045`. Only a solve adds a row to the [SQLite log](play/PuzzleLogger.hpp) at `data/puzzle_log.db`.

On the desktop, **Recent solves** shows the last six solves for the current size and difficulty. **Best** shows your fastest time for that combination. Open **History** to see all solves, newest first. Each row includes the puzzle ID, size, difficulty and time. Press Esc to return to the board.

To replay a board, click the copy icon beside its ID on the board or in **History**. Open **Paste ID**, paste the code and choose **Play puzzle**. Replay starts with empty cells and a fresh timer. Solving the same puzzle twice creates two history entries. Replay requires the matching file in `data/puzzles/`, so keep that directory alongside the database.

## Architecture

[![KenKen class diagram showing gameplay, generation, validation, the puzzle model and storage](docs/KenKen.png)](docs/KenKen.svg)

[Full-size diagram](docs/KenKen.svg) · [PlantUML source](docs/KenKen.puml)

The boundary between generation and play is [`Session<S>`](play/Session.hpp). The template parameter `S` fixes the board size. Each session holds three views of the game.

- [`Puzzle<S>`](model/Puzzle.hpp) owns the solved grid and cages. It keeps the answer key available for checking a completed board.
- `clues()` gives the interface each cage's coordinates, operation and target. The hidden digits stay inside the puzzle.
- [`Solution<S>`](user_solution/Solution.hpp) stores the player's entries and edit history. A zero represents an empty cell.

The [raylib frontend](main.cpp) draws the board, handles input and checks for a new puzzle each frame. The [terminal interface](play/Terminal.cpp) parses commands, converts coordinates to zero-based indices and redraws the board after each edit. Both use [`BoardNavigation`](play/BoardNavigation.cpp) to map cells to cages. The desktop uses that map to highlight and jump between cages. The terminal uses it to assign letters.

`isSolved()` compares the entire answer grid with the stored solution. Giving up changes what `displayValueAt()` returns, leaving the player's edits intact and keeping `isSolved()` false.

## How puzzles are generated

[`iGenerator<S>`](generator/iGenerator.hpp) runs the same generation and validation steps for all three difficulties. Each subclass supplies its own rules.

| Difficulty | Cells per arithmetic cage | Required operations | Single-cell share of all cages |
| --- | --- | --- | --- |
| [Easy](generator/GeneratorEasy.hpp) | 2 | +, − | 20–35% |
| [Medium](generator/GeneratorMedium.hpp) | 2–3 | +, −, × | 5–15% |
| [Difficult](generator/GeneratorDifficult.hpp) | 2–5 | +, −, ×, ÷ | 0–5% |

1. **Fill the solution.** [`PuzzleBuilder`](generator/PuzzleBuilder.hpp) uses [recursive backtracking](#cyclic-latin-squares-and-recursive-backtracking) to build a Latin square and reject grids where every row is a rotation of the first.
2. **Grow the cages.** Starting from unused cells, the builder adds neighbors that share an edge. It picks a legal operation and computes its target from the hidden digits. Subtraction uses an absolute difference. Division requires an exact quotient. Both use two cells.
3. **Check the layout.** The board must have horizontal and vertical connections, every operation required by its level, and the right share of single-cell cages. A single cell displays its value as the target.
4. **Verify the clues.** The generator checks the candidate and counts solutions. If a layout misses the rules or has multiple solutions, it can try a new partition of the same square. It allows up to 100 layouts per square and 100 squares before throwing `std::runtime_error`.

### Cyclic Latin squares and recursive backtracking

Both grids below are **Latin squares**. Each digit appears exactly once in every row and column. The generator calls the left grid **cyclic** because its rows are all rotations of `1 2 3 4`, shifted left by 0, 2, 1 and 3 places. Once you know the first row and spot the pattern, you can fill any other row from its first digit alone, without using the cage clues.

```text
Cyclic           After backtracking
1 2 3 4          1 2 3 4
3 4 1 2          3 4 1 2
2 3 4 1          2 1 4 3
4 1 2 3          4 3 2 1
```

Shuffling the digits can still produce the grid on the left. The generator uses a rotation check to decide when to backtrack.

1. **Try a digit.** [`fill(index)`](generator/PuzzleBuilder.hpp) visits cells in row order. It shuffles the candidates, places a digit unused in that row and column, marks it in both bit masks and calls `fill(index + 1)`.
2. **Check for rotations.** Once the grid is full, `fill()` returns `!cyclic()`. For each later row, `cyclic()` finds its starting digit in the first row and compares the digits in order, wrapping around at the end. Every comparison succeeds on the left, so `fill()` returns `false`.
3. **Try another choice.** When a recursive call fails, its caller clears the digit's bit in both masks and tries the next candidate. In this example, the last six cells have no alternative. At row 3, column 2, the search can replace `3` with `1` and refill the remaining cells. The new row `2 1 4 3` breaks the pattern because a rotation starting with `2` would continue with `3`.

The [generator tests](tests/GeneratorTest.hpp) check that at least one row breaks the pattern for each of the nine size and difficulty combinations. After the generator builds the cages, a separate [uniqueness check](validation/UniquenessValidator.hpp) verifies that the clues allow exactly one solution.

### What the validators check

| File | Question it answers |
| --- | --- |
| [GridValidator.hpp](validation/GridValidator.hpp) | Does every coordinate fall on the board and appear exactly once? Are all digits in range and unique within each row and column? |
| [CageValidator.hpp](validation/CageValidator.hpp) | Is the cage nonempty, with distinct coordinates connected by shared edges? Does its size fit the operation, and do its digits produce the target? A depth-first search catches disconnected groups. |
| [UniquenessValidator.hpp](validation/UniquenessValidator.hpp) | Can the visible clues alone produce exactly one solution? The search starts with a blank grid, tries the cell with the fewest legal digits and stops as soon as it finds a second solution. |

The first two checks establish that the stored answer works. The last check rules out a different answer that works just as well. [Grid errors](error/GridErrors.hpp) and [cage errors](error/CageErrors.hpp) identify specific failures, including duplicate coordinates, incomplete coverage and incorrect arithmetic.

## Puzzle codes and SHA-256

A code such as `x4WU29uY8Q` has a size prefix (`x4`, `x5` or `x6`) and eight case-sensitive base-62 characters. [`PuzzleIdGenerator`](puzzle_id/PuzzleIdGenerator.hpp) assigns it in three steps.

1. **Build a stable description.** Write the size and solved digits in row order. For each cage, sort its cell indices and append the operation and target. Sort the resulting clues. Reordering the cages or changing only the difficulty label leaves the description unchanged.
2. **Hash the description.** [Sha256.hpp](puzzle_id/Sha256.hpp) appends a padding bit, zeros and the original bit length. For each 512-bit block it expands 16 words into 64 and runs 64 rounds of rotations, bitwise operations and 32-bit addition. The eight final words form the 256-bit digest.
3. **Choose a short code.** Take the first 64 bits modulo 62⁸ and encode the result using `0–9`, `A–Z` and `a–z`. If the code is taken, compare the full descriptions. An exact repeat keeps its code. A different puzzle tries the next suffix, wrapping around when necessary.

The [collision test](tests/PuzzleIdGeneratorTest.hpp) uses two different boards that both request `x6KuzMz6pY`. The first keeps it and the second receives `x6KuzMz6pZ`.

[`PuzzleCache`](play/PuzzleCache.hpp) saves the board and its assignment under `data/puzzles/`. It encodes the ID's bytes in hexadecimal for the `.kk` filename, preserving case even on case-insensitive filesystems. The short code alone cannot reconstruct the puzzle. A separate full SHA-256 checksum lets the cache detect damaged records before parsing them.

## Undo, redo and RAII

[`ActionHistory`](user_solution/ActionHistory.hpp) is a doubly linked list with a cursor pointing to the last applied [`Action`](user_solution/Action.hpp). Each ordinary edit records the cell, its previous digit and its new digit. `Z` moves back through these edits and `Y` moves forward.

| Action on one cell | Visible digit | What the cursor does |
| --- | --- | --- |
| Enter 3, then replace it with 4 | 4 | Points to the change from 3 to 4. |
| Undo | 3 | Steps back and restores the previous value. |
| Redo | 4 | Moves forward and reapplies the change. |
| Undo, then enter 2 | 2 | Drops the old redo path and records the change from 3 to 2. |

Reset collects all filled cells in one action, so a single undo restores the whole board. Repeating a value or resetting an empty board leaves the history alone.

**Resource acquisition is initialization (RAII)** ties each node's lifetime to its owners. `std::make_shared` creates a node, `next` owns its successor through a `shared_ptr`, and `previous` uses a non-owning `weak_ptr` so adjacent nodes cannot keep each other alive. Moving the history transfers ownership and the cursor. Its destructor releases the nodes iteratively to avoid deep recursion after a long game.

## Worker pools and multithreading

[`GenerationPool`](play/GenerationPool.hpp) turns a board size, difficulty and optional seed into a job. [`WorkerPool`](play/WorkerPool.hpp) runs jobs on a fixed number of `std::jthread` workers. The desktop uses two workers and four queue slots. The terminal uses one worker and one slot.

[![UML activity diagram following one request through queue admission, concurrent caller and worker actions, and future completion](docs/WorkerPool.png)](docs/WorkerPool.svg)

[Full-size activity diagram](docs/WorkerPool.svg) · [PlantUML source](docs/WorkerPool.puml)

- **Queueing.** A mutex protects a bounded FIFO ring buffer. When the queue fills, `submit()` waits for space and `trySubmit()` returns `std::nullopt`. Both throw `std::logic_error` after closure.
- **Parallel work.** A worker removes the oldest job, releases the lock and signals that space is available. Generation runs outside the lock. A supplied seed creates a local `std::mt19937` for reproducible tests. Otherwise each worker uses its own thread-local engine.
- **Results.** A `std::packaged_task` delivers a session or an exception through a future. The terminal calls `submit()` and waits with `get()`. The desktop calls `trySubmit()` and polls one pending future with `wait_for(0ms)` each frame. You can keep editing the current board, and its timer runs until you finish or the new board takes over.
- **Shutdown.** `close()` wakes waiting workers and producers. Workers drain accepted jobs and exit. The `jthread` objects join before the queue and mutex are destroyed.

## Tests

On Linux or WSL, [SETUP_ONCE.sh](SETUP_ONCE.sh) installs CxxTest in `tests/.build/cxxtest/`. After setup, run the full suite with Make or pass a suite name to the [Python runner](tests/run.py).

```sh
make test
python3 tests/run.py WorkerPoolTest
```

On Windows or macOS, extract the [CxxTest archive used by the setup script](https://codeload.github.com/CxxTest/cxxtest/tar.gz/a19f85fdf90f97e16d6e3e7e3d2d68c31cd89e3c) and set `CXXTEST_ROOT` to the folder containing `bin/cxxtestgen`. An existing checkout also works. On Windows, build the game first to create `.deps/windows/sqlite3.o`, then run `python tests/run.py` with Python 3.

The [test suites](tests/) cover all nine size and difficulty combinations, validation, navigation, undo and redo, SHA-256 and ID collisions. [Cache tests](tests/PuzzleCacheTest.hpp) check replay after a restart and rejection of damaged files. [Logger tests](tests/PuzzleLoggerTest.hpp) check timing, repeated solves and best times. [Worker pool tests](tests/WorkerPoolTest.hpp) exercise concurrent jobs, queue limits, exception delivery and shutdown.

With a graphical display, run `./bin/main --screenshot board.png` or `.\bin\KenKen.exe --screenshot board.png` to check desktop rendering. The game saves the first playable board as a PNG and exits.
