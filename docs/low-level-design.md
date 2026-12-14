# KenKen engine · Low-level design

The engine is a header-only C++20 library. A caller chooses a board size and a
difficulty, then receives a `Puzzle<S>` containing the clues and the completed
grid. Every puzzle returned by `generate()` has exactly one solution. Difficulty
comes from the selected generator's rules and stays fixed during retries.

![Generation pipeline with retry limits](architecture.svg)

[Class relationships](#class-relationships) · [Generation](#generation) ·
[Validation](#validation) · [Failures](#failures) · [Tests](#tests)

## Class relationships

![Class diagram showing virtual methods, dependencies and ownership](classes.svg)

### Compile-time size and runtime difficulty

[`PuzzleSize`](../model/PuzzleSize.hpp) supplies the non-type template argument
`S`. Its integer value `N` fixes the dimensions of the board, masks and solution
arrays. The supported sizes are 4, 5 and 6. Changing size at runtime requires
dispatching to a different template specialization.

[`iGenerator<S>`](../generator/iGenerator.hpp) implements the **Template Method**
pattern. The two `generate` overloads and `validate` are non-virtual. The derived
classes override `rules()` and `getDifficulty()`. A call through an
`iGenerator<PuzzleSize::x5>&` can select any of the three levels for a 5×5 board.
The virtual destructor supports deletion through a base pointer.

### Example · Generate a 5×5 puzzle

```cpp
#include "generator/GeneratorMedium.hpp"
#include <iostream>
#include <random>

int main()
{
    GeneratorMedium<PuzzleSize::x5> medium;
    const iGenerator<PuzzleSize::x5>& generator = medium;
    std::mt19937 rng(42);
    const auto puzzle = generator.generate(rng);
    const auto& grid = puzzle.grid();

    for (const Cage& cage : grid.cages()) {
        std::cout << cage.getTarget() << ' ' << operationToString(cage.getOperation());
        for (const Cell& cell : cage.getCells())
            std::cout << " (" << cell.loc.x << ',' << cell.loc.y << ')';
        std::cout << '\n';
    }
}
```

The example prints the clue and coordinates for each cage. It deliberately omits
`Cell::value`, which contains the answer. The caller owns the seeded engine and
each request advances it. The no-argument overload seeds a local engine from
`std::random_device`. Reproducing a run also depends on the standard library's
shuffle and distribution implementations.

### Ownership and coordinate conventions

| Type | Stored data | Caller contract |
| --- | --- | --- |
| [`Puzzle<S>`](../model/Puzzle.hpp) | One grid and a [`Difficulty`](../model/Difficulty.hpp) | Keep the puzzle alive while holding the reference from `grid()`. |
| [`Grid<S>`](../model/Puzzle.hpp) | Moved cage vector and a separate `N × N` array of solution digits | `cages()` borrows the vector. `valueAt(x,y)` checks bounds and reads a digit in constant time. |
| [`Cage`](../model/Cage.hpp) | Cells, integer target and [`Operation`](../model/Operation.hpp) | Read the clue through `getOperation()` and `getTarget()`. A single-cell clue uses `None`. |
| [`Cell` and `CellRaw`](../model/Cell.hpp) | A solution digit and a pair of zero-based coordinates | `x` indexes the row and `y` the column. The flat index is `x * N + y`. |

`Grid::operator==` compares the stored solution with a fixed-size answer array.
`mismatchedCells()` returns every differing coordinate in row-major order.
Both operations take at most O(N²) time.

**Construction precondition.** The public `Grid` constructor writes directly to
`solutionValues_[x][y]`. Invalid coordinates can cause an out-of-bounds write.
Call `generator.validate(cages)` before constructing a grid or puzzle from
external cages. The generation path already performs this check.

## Generation

### Difficulty rules

Each derived class returns a `GeneratorRules` value. The maximum size applies
to a cage, and the percentage counts single-cell cages out of **all cages**.

| Implementation | Arithmetic cage size | Required operations | Single-cell share |
| --- | --- | --- | --- |
| [`GeneratorEasy`](../generator/GeneratorEasy.hpp) | 2 | +, − | 20–35% |
| [`GeneratorMedium`](../generator/GeneratorMedium.hpp) | 2–3 | +, −, × | 5–15% |
| [`GeneratorDifficult`](../generator/GeneratorDifficult.hpp) | 2–5 | +, −, ×, ÷ | 0–5% |

For example, one single-cell cage among 11 cages gives 9.1% on a medium
board. On a 6×6 board, even one single leaves room for at most 17
arithmetic cages. One single among 18 cages exceeds 5%, so difficult boards
have no singles at any supported size.

### One request, step by step

1. **Build the square.** The constructor of [`PuzzleBuilder<S>`](../generator/PuzzleBuilder.hpp)
   copies the rules and borrows the random engine. `fill(index)` shuffles
   digits 1 through N, checks row and column bit masks, places a digit and
   recurses. Failure clears the two bits before trying the next digit.
   At a full board, `cyclic()` rejects the result if every row is a rotation
   of the first. Other kinds of symmetry can still occur.
2. **Partition it.** `tryLayout()` shuffles the cell indices and starts each
   cage at the next unused cell. `grow()` chooses a target size from two to
   the configured maximum and expands through available orthogonal neighbors.
   An exhausted frontier can leave a shorter cage or a single. The layout
   must include both vertical and horizontal connections. A bent cage can
   satisfy both conditions.
3. **Assign clues.** `makeCage()` chooses a legal operation from the rules.
   For two digits `a ≤ b`, subtraction gives `b − a` and division requires
   `b % a == 0`. Larger cages use sums or products. A single exposes its digit.
4. **Check the layout.** Missing operations, missing directions or a single-cell
   share outside the configured interval produce an empty vector. The generator
   skips validation and tries another layout on the same square.
5. **Validate and return.** An accepted layout passes through the three checks
   below. A unique candidate moves into `Puzzle<S>` with the selected difficulty.
   An ambiguous candidate consumes one layout attempt.

The outer loop creates up to 100 builders. Each builder gets up to 100 layout
attempts. This bounds the number of candidates at 10,000 per request. The
recursive searches have variable cost, so the limit gives no wall-clock guarantee.

## Validation

`iGenerator::validateAndCheckUniqueness()` runs these checks in order. Both
generation and public `validate(cages)` use the same path.

| Order | Component | Contract |
| --- | --- | --- |
| 1 | [`GridValidator<S>`](../validation/GridValidator.hpp) | Verify coordinate bounds, exact coverage, digit range and row/column uniqueness in the supplied answer. |
| 2 | [`CageValidator`](../validation/CageValidator.hpp) | Check each cage for nonempty, distinct cells, orthogonal connectivity by depth-first traversal, legal size and matching arithmetic. |
| 3 | [`UniquenessValidator<S>`](../validation/UniquenessValidator.hpp) | Test whether exactly one Latin square satisfies the visible clues. Ignore stored solution digits. |

**Scope of validation.** Passing `validate(cages)` establishes puzzle validity
and uniqueness. It does not classify a puzzle as easy, medium or difficult.
Only `tryLayout()` enforces the requested difficulty profile during generation.

### Why the third check matters

A 4×4 board with one `10+` cage per row admits every 4×4 Latin square.
A supplied answer can pass both definition checks while the clues still
leave multiple answers. The uniqueness check starts with an empty grid so
the supplied answer cannot force the outcome.

1. `hasUniqueSolution()` builds a local `Search`. Its `clues` array maps each
   index to a borrowed cage pointer. It rejects missing, overlapping or
   out-of-bounds coordinates before searching.
2. `count(2)` removes used row and column digits from the candidate mask.
   `possible()` checks the target against a proposed digit. For a sum with
   `k` cells remaining, the residual target must lie between `k` and `k * N`.
   Products must divide exactly and finish at one. `hasPartner()` checks the
   second operand of a subtraction or division clue.
3. The search chooses a cell with few legal digits, immediately taking a
   singleton when encountered. It assigns one candidate, updates both masks,
   recurses with the remaining solution limit, then undoes the assignment.
4. A complete assignment contributes one. A dead end contributes zero.
   Finding two solutions ends the search. No solution grid leaves this API.

Grid and cage checks take expected O(N²) time for generated puzzles, assuming
average constant-time hash operations. Both recursive searches can take
exponential time in the number of cells. Each reaches at most N² placements
and uses O(N²) board and mask storage. Search effort never changes the level.

## Failures

| Condition | Behavior |
| --- | --- |
| Bad coordinates, coverage or stored digits | A [grid exception](../error/GridErrors.hpp) derived from `std::invalid_argument` propagates immediately. |
| Disconnected cage, invalid size or wrong target | A [cage exception](../error/CageErrors.hpp) derived from `std::invalid_argument` propagates immediately. |
| Uniqueness check returns false | `generate` retries the layout. Public `validate` throws `std::invalid_argument`. |
| Invalid maximum cage size or no eligible operation | `PuzzleBuilder` throws `std::invalid_argument`. |
| No square can be built or the generation budget is exhausted | `std::runtime_error` reaches the caller. |
| Invalid lookup through `Grid::valueAt` | `std::out_of_range` reaches the caller. |

## Tests

Run `python tests/run.py` from the repository root after the
[CxxTest setup](../README.md#running-the-tests).

| Suite | Design behavior covered |
| --- | --- |
| [GeneratorTest](../tests/GeneratorTest.hpp) | Runtime dispatch, all nine size/level combinations, layout rules, cyclic row rejection and public validation |
| [UniquenessValidatorTest](../tests/UniquenessValidatorTest.hpp) | Blank answer digits, all arithmetic operations, impossible and ambiguous clues, invalid coverage |
| [GridValidatorTest](../tests/GridValidatorTest.hpp) | Grid bounds, coverage, digit ranges and Latin square constraints |
| [CageValidatorTest](../tests/CageValidatorTest.hpp) | Connectivity, repeated cells, clue sizes and arithmetic |
| [GridComparisonTest](../tests/GridComparisonTest.hpp) | Grid equality and mismatch coordinates |
