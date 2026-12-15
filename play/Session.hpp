#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "../model/Puzzle.hpp"
#include "../user_solution/Solution.hpp"

namespace kenken::play {

// Only the coordinates and arithmetic are visible to the player.
struct Clue {
    std::vector<CellRaw> cells;
    int target;
    Operation operation;
};

template <PuzzleSize S> class Session {
public:
    explicit Session(Puzzle<S> puzzle)
        : puzzle_(std::move(puzzle))
    {
        const auto& cages = puzzle_.grid().cages();
        clues_.reserve(cages.size());
        for (const Cage& cage : cages) {
            Clue clue{{}, cage.getTarget(), cage.getOperation()};
            clue.cells.reserve(cage.getCells().size());
            for (const Cell& cell : cage.getCells())
                clue.cells.push_back(cell.loc);
            clues_.push_back(std::move(clue));
        }
    }

    constexpr std::size_t size() const { return puzzle_.size(); }
    Difficulty getDifficulty() const { return puzzle_.getDifficulty(); }
    const std::vector<Clue>& clues() const { return clues_; }

    user::Solution<S>& answers() { return answers_; }
    const user::Solution<S>& answers() const { return answers_; }

    // Revealing the answer ends the attempt without editing the player's history.
    void giveUp()
    {
        if (!isSolved())
            gaveUp_ = true;
    }

    bool gaveUp() const { return gaveUp_; }

    int displayValueAt(int x, int y) const
    {
        return gaveUp_ ? puzzle_.grid().valueAt(x, y) : answers_.valueAt(x, y);
    }

    bool isSolved() const { return !gaveUp_ && puzzle_.grid() == answers_.values(); }

    std::vector<CellRaw> mismatchedCells() const
    {
        return puzzle_.grid().mismatchedCells(answers_.values());
    }

private:
    friend class PuzzleCache;

    Puzzle<S> puzzle_;
    std::vector<Clue> clues_;
    user::Solution<S> answers_;
    bool gaveUp_ = false;
};

} // namespace kenken::play
