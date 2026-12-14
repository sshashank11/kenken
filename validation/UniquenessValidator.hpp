#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cstdlib>
#include <vector>

#include "../model/Cage.hpp"
#include "../model/PuzzleSize.hpp"

// Count completions of the clues, never using Cell::value as a given.
template <PuzzleSize S> class UniquenessValidator {
    static constexpr int N = static_cast<int>(S);
    static constexpr unsigned all = (1u << N) - 1;

    struct Search {
        std::array<const Cage*, N * N> clues{};
        std::array<int, N * N> values{};
        std::array<unsigned, N> rows{}, columns{};

        unsigned available(int index) const
        {
            return all & ~(rows[index / N] | columns[index % N]);
        }

        static int position(const Cell& cell)
        {
            return cell.loc.x * N + cell.loc.y;
        }

        bool hasPartner(const Cage& cage, int index, int value) const
        {
            const auto& cells = cage.getCells();
            const int pos = position(cells[0]) == index ? position(cells[1]) : position(cells[0]);
            const int target = cage.getTarget();
            unsigned partners = values[pos] ? 1u << (values[pos] - 1) : available(pos);
            while (partners) {
                const int other = std::countr_zero(partners) + 1;
                partners &= partners - 1;
                if (cage.getOperation() == Operation::Subtraction) {
                    if (std::abs(value - other) == target)
                        return true;
                } else if (std::max(value, other) == 1LL * target * std::min(value, other)) {
                    return true;
                }
            }
            return false;
        }

        bool possible(const Cage& cage, int index, int value) const
        {
            const auto op = cage.getOperation();
            int target = cage.getTarget();
            if (op == Operation::None)
                return value == target;
            if (op == Operation::Subtraction || op == Operation::Division)
                return hasPartner(cage, index, value);

            // Subtract or divide out assigned digits to bound the remaining clue.
            int remaining = 0;
            for (const Cell& cell : cage.getCells()) {
                const int pos = position(cell);
                const int digit = pos == index ? value : values[pos];
                if (!digit) {
                    ++remaining;
                } else if (op == Operation::Addition) {
                    target -= digit;
                } else {
                    if (target % digit != 0)
                        return false;
                    target /= digit;
                }
            }

            if (op == Operation::Addition)
                return remaining <= target && target <= remaining * N;
            return remaining ? target > 0 : target == 1;
        }

        int count(int limit)
        {
            // Branch on the cell with the fewest legal digits.
            int best = -1;
            unsigned choices = 0;
            for (int i = 0; i < N * N; ++i) {
                if (values[i])
                    continue;
                unsigned mask = available(i);
                for (unsigned bits = mask; bits; bits &= bits - 1) {
                    const int digit = std::countr_zero(bits) + 1;
                    if (!possible(*clues[i], i, digit))
                        mask &= ~(1u << (digit - 1));
                }
                if (!mask)
                    return 0;
                if (best == -1 || std::popcount(mask) < std::popcount(choices)) {
                    best = i;
                    choices = mask;
                    if (std::has_single_bit(mask))
                        break;
                }
            }
            if (best == -1)
                return 1;

            int found = 0;
            while (choices && found < limit) {
                const unsigned bit = choices & -choices;
                choices &= choices - 1;
                values[best] = std::countr_zero(bit) + 1;
                rows[best / N] |= bit;
                columns[best % N] |= bit;
                found += count(limit - found);
                columns[best % N] ^= bit;
                rows[best / N] ^= bit;
                values[best] = 0;
            }
            return found;
        }
    };

public:
    bool hasUniqueSolution(const std::vector<Cage>& cages) const
    {
        Search search;
        for (const Cage& cage : cages) {
            const auto size = cage.getCells().size();
            const auto op = cage.getOperation();
            if ((op == Operation::None && size != 1) ||
                ((op == Operation::Subtraction || op == Operation::Division) && size != 2) ||
                ((op == Operation::Addition || op == Operation::Multiplication) && size < 2) ||
                op < Operation::None || op > Operation::Division || cage.getTarget() < 0)
                return false;

            for (const Cell& cell : cage.getCells()) {
                const auto [x, y] = cell.loc;
                if (x < 0 || x >= N || y < 0 || y >= N || search.clues[x * N + y])
                    return false;
                search.clues[x * N + y] = &cage;
            }
        }
        return std::ranges::find(search.clues, nullptr) == search.clues.end() &&
               search.count(2) == 1;
    }
};
