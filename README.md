# kenken
A C++ built Kenken generator engine

[Low-level design](docs/low-level-design.md) · [Architecture diagram](docs/architecture.svg) · [Class diagram](docs/classes.svg)

[Frontend guide](play/README.md) · [Player answers](user_solution/README.md) · [Timer and PuzzleLogger](play/README.md#timer-and-puzzlelogger)

## Playing the game

The desktop frontend in [`main.cpp`](main.cpp) uses [raylib](https://www.raylib.com)
and SQLite. Install raylib (`brew install raylib` on macOS), then build and run from
the repository root.

```sh
make run
```

Click a cell or use the arrow keys, then type or tap a digit. Backspace erases,
Z undoes and Y redoes. Click the size or difficulty box to cycle it and generate a
new board. Boards are saved to `data/puzzles/` and solves to `data/puzzle_log.db`.
`./kenken --screenshot out.png` saves the first playable frame and exits.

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

Use Python 3 and a C++20 compiler with support for `<format>`. From the repository
root, run the following once to install CxxTest locally.

```sh
git clone --depth 1 https://github.com/CxxTest/cxxtest.git tests/.build/cxxtest
```

If you already have a CxxTest checkout, you can set `CXXTEST_ROOT` to its root
directory and skip the clone.

Run all suites or select one by name.

```sh
python tests/run.py
python tests/run.py GridComparisonTest
```

The script generates a runner from `tests/*Test.hpp`, compiles it with `g++` and links SQLite
(override with `CXX`), and runs it. Generated files stay in `tests/.build/`.
