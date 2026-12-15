# kenken
A C++ built Kenken generator engine

[Low-level design](docs/low-level-design.md) · [Architecture diagram](docs/architecture.svg) · [Class diagram](docs/classes.svg)

[Frontend guide](play/README.md) · [Player answers](user_solution/README.md) · [Timer and PuzzleLogger](play/README.md#timer-and-puzzlelogger)

## Build and play

The desktop game uses [raylib](https://www.raylib.com) and SQLite. From the repository
root on x86-64 Linux, use a C++20 compiler with `<format>` (tested with GCC 13),
Make, Python 3 and curl or wget. The setup downloads checksum-verified dependencies
and keeps them in the project. It needs network access on the first run.

```sh
bash SETUP_ONCE.sh
make exe
./bin/main
```

The graphical version uses an X11 display and OpenGL. On Windows with MSYS2 UCRT64
GCC on PATH, run `.\build-windows.ps1` in PowerShell and open `bin\KenKen.exe`.
On macOS, the setup uses Homebrew for raylib and SQLite.

| Control | Action |
| --- | --- |
| Click a cell or press an arrow key | Move the selection one cell at a time |
| Shift + arrow | Jump to the first cell of the next cage in that direction |
| Number row, keypad or on-screen key | Enter a digit |
| Backspace or Delete | Clear the selected cell |
| R | Clear all entries as one undoable edit. The timer keeps running. |
| G then G | Press twice within 1.5 seconds to give up and show the solution without scoring |
| Z / Y | Undo / redo |
| N | Start a new puzzle with the current settings |

The selected cage is shaded. Movement stops at the edge of the board. Click the
size or difficulty control to cycle it and start a new game. Saved boards go in
`data/puzzles/` and solve times go in `data/puzzle_log.db`. Use Paste ID to replay
a board saved on this device. `./bin/main --screenshot out.png` saves the first
playable frame and exits.

### Terminal play

On Linux without a display, `./bin/main` automatically starts a 4×4 Easy puzzle.
Use `./bin/main --terminal` to select this mode explicitly. It shares the generator,
answer history, timer, cache and database with the desktop game. Each letter
identifies one cage. Enter a row, column and digit, using 1-based coordinates.
Use 0 to clear a cell, `r` to clear all entries, `z` or `y` to undo or redo, and `q` to quit.
Enter `gg` on one line or `g` on two consecutive lines to give up and show the solution.

```sh
valgrind --leak-check=full --error-exitcode=1 ./bin/main --terminal
```

This command checks the terminal path. The desktop path loads graphics drivers
that can produce additional Valgrind reports on Linux.

## Generating a puzzle

Choose a generator and one of the supported board sizes (4×4, 5×5 or 6×6).

```cpp
#include "generator/GeneratorMedium.hpp"

GeneratorMedium<PuzzleSize::x5> medium;
const iGenerator<PuzzleSize::x5>& generator = medium;
const auto puzzle = generator.generate();
const auto& cages = puzzle.grid().cages();
```

| Difficulty | Cells per arithmetic cage | Operations | Single-cell share of all cages |
| --- | --- | --- | --- |
| Easy | 2 | +, − | 20–35% |
| Medium | 2–3 | +, −, × | 5–15% |
| Difficult | 2–5 | +, −, ×, ÷ | 0–5% |

Every puzzle uses all the operations listed for its level. Subtraction and exact
division use two cells. The percentage limits apply to whole cages, so difficult
puzzles on the supported boards have no single-cell clues. Each layout includes
both horizontal and vertical connections.

Randomized recursive backtracking fills the Latin square and rejects boards where
every row is a rotation of the first. The generator checks the grid and cage
definitions, then checks uniqueness using only the clue locations, operations
and targets. The search stops at a second solution. The selected difficulty
stays fixed throughout generation.

Pass a seeded `std::mt19937` to `generate(rng)` to reproduce a run with the same
C++ standard library. If 100 layouts on each of 100 boards fail, generation
throws `std::runtime_error`.

## Generating puzzle IDs

Reuse one [`PuzzleIdGenerator`](puzzle_id/PuzzleIdGenerator.hpp) for all puzzles
in a collection. It accepts any of the three board sizes.

```cpp
#include "generator/GeneratorMedium.hpp"
#include "puzzle_id/PuzzleIdGenerator.hpp"

PuzzleIdGenerator ids;
const auto puzzle = GeneratorMedium<PuzzleSize::x5>{}.generate();
const auto id = ids.generate(puzzle);
```

Each ID starts with `x4`, `x5` or `x6` and has eight more case-sensitive letters
or digits. The generator hashes the size, row-major solution and sorted cage
definitions (cells, operation and target) with SHA-256. Reordering cages or
their cells, or changing only the difficulty label, preserves the ID.

The first 64 bits of the digest select one of 62⁸ suffixes. If two different
puzzles land on the same ID, the first keeps it and the generator tries the
next suffix. It compares the full puzzle encodings to recognize repeats.

Standalone generators keep assignments in memory. For replay across restarts,
use [`PuzzleCache`](play/PuzzleCache.hpp) as the collection's ID generator.
`cache.store(puzzle)` or `cache.store(session)` returns the assigned ID and
saves the solution and cages. The short ID alone cannot recover a lost board.
See [replay from History](play/README.md#replay-from-history) for integration.

## Running the tests

The Linux setup installs CxxTest. On other platforms, set `CXXTEST_ROOT` to an
existing checkout or install it locally with the following command.

```sh
git clone --depth 1 https://github.com/CxxTest/cxxtest.git tests/.build/cxxtest
```

Run all suites or select one by name.

```sh
make test
python3 tests/run.py BoardNavigationTest
```

The script generates a runner from `tests/*Test.hpp`, compiles it with `g++` and links SQLite
(override with `CXX`), and runs it. Generated files stay in `tests/.build/`.
