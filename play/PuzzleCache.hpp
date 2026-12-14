#pragma once

#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <locale>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "../puzzle_id/PuzzleIdGenerator.hpp"
#include "../validation/CageValidator.hpp"
#include "../validation/GridValidator.hpp"
#include "Session.hpp"

namespace kenken::play {

// One writer per collection. Each published file permanently reserves its ID.
class PuzzleCache {
public:
    explicit PuzzleCache(const std::filesystem::path& directory)
        : directory_(std::filesystem::absolute(directory))
    {
        std::filesystem::create_directories(directory_);
    }

    template <PuzzleSize S> std::string store(const Session<S>& session) const
    {
        return store(session.puzzle_);
    }

    template <PuzzleSize S> std::string store(const Puzzle<S>& puzzle) const
    {
        validate<S>(puzzle.grid().cages(), puzzle.getDifficulty());
        const auto tryClaim = [&](const std::string& id, const std::string& key) {
            if (auto saved = load<S>(id))
                return PuzzleIdGenerator::encode(*saved) == key;
            write(id, puzzle);
            return true;
        };
        return PuzzleIdGenerator::assign(PuzzleIdGenerator::encode(puzzle), tryClaim);
    }

    // Difficulty belongs to the attempt. ID-only replay uses the first saved label.
    template <PuzzleSize S>
    std::optional<Session<S>> replay(std::string_view id,
                                     std::optional<Difficulty> level = {}) const
    {
        auto puzzle = load<S>(id, level);
        if (!puzzle)
            return std::nullopt;
        return Session<S>(std::move(*puzzle));
    }

    using AnySession =
        std::variant<Session<PuzzleSize::x4>, Session<PuzzleSize::x5>, Session<PuzzleSize::x6>>;

    std::optional<AnySession> replay(std::string_view id,
                                     std::optional<Difficulty> level = {}) const
    {
        if (id.starts_with("x4"))
            return replay<PuzzleSize::x4>(id, level);
        if (id.starts_with("x5"))
            return replay<PuzzleSize::x5>(id, level);
        if (id.starts_with("x6"))
            return replay<PuzzleSize::x6>(id, level);
        return std::nullopt;
    }

private:
    std::filesystem::path directory_;

    // Hex preserves case distinctions even on case-insensitive filesystems.
    std::filesystem::path pathFor(std::string_view id) const
    {
        std::string name;
        for (unsigned char c : id)
            name += std::format("{:02x}", c);
        return directory_ / (name + ".kk");
    }

    static std::string checksum(std::string_view data)
    {
        std::string result;
        for (auto word : kenken::detail::sha256(data))
            result += std::format("{:08x}", word);
        return result;
    }

    static void validateDifficulty(Difficulty level)
    {
        if (level < Difficulty::Easy || level > Difficulty::Difficult)
            throw std::invalid_argument("Unknown puzzle difficulty");
    }

    template <PuzzleSize S> static void validate(const std::vector<Cage>& cages, Difficulty level)
    {
        validateDifficulty(level);
        GridValidator<S>{}.validateDefinition(cages);
        CageValidator validator;
        for (const auto& cage : cages) {
            const auto op = cage.getOperation();
            if (op < Operation::None || op > Operation::Division)
                throw std::invalid_argument("Unknown cage operation");
            // Grid validation guarantees positive digits. Protect CageValidator's int product
            // from oversized cages in malformed files.
            if (op == Operation::Multiplication) {
                int product = 1;
                for (const auto& cell : cage.getCells()) {
                    if (product > std::numeric_limits<int>::max() / cell.value)
                        throw std::invalid_argument("Cage product overflows");
                    product *= cell.value;
                }
            }
            validator.validateDefinition(cage.getCells(), op, cage.getTarget());
        }
    }

    template <PuzzleSize S> void write(const std::string& id, const Puzzle<S>& puzzle) const
    {
        // Version 1 stores the original cage and cell order. Each cell carries its solution.
        const auto& cages = puzzle.grid().cages();
        auto data = std::format("KK1 {} {} {}\n", id, static_cast<int>(puzzle.getDifficulty()),
                                cages.size());
        for (const auto& cage : cages) {
            data += std::format("{} {} {}", static_cast<int>(cage.getOperation()), cage.getTarget(),
                                cage.getCells().size());
            for (const auto& cell : cage.getCells())
                data += std::format(" {} {} {}", cell.loc.x, cell.loc.y, cell.value);
            data += '\n';
        }

        const auto path = pathFor(id);
        auto temp = path;
        temp += ".tmp";
        std::ofstream out;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(temp, std::ios::binary);
        out << checksum(data) << '\n' << data;
        out.close();
        std::filesystem::rename(temp, path);
    }

    template <PuzzleSize S>
    std::optional<Puzzle<S>> load(std::string_view id, std::optional<Difficulty> level = {}) const
    {
        constexpr int n = static_cast<int>(S);
        if (id.size() != 2 + PuzzleIdGenerator::suffixLength || id[0] != 'x' || id[1] != '0' + n ||
            id.find_first_not_of(PuzzleIdGenerator::alphabet, 2) != std::string_view::npos)
            return std::nullopt;

        const auto path = pathFor(id);
        if (!std::filesystem::exists(path))
            return std::nullopt;

        // Even 36 separate cages take less than 1 KiB. Bound reads before parsing.
        constexpr std::size_t digestLength = 64;
        const auto size = std::filesystem::file_size(path);
        if (size <= digestLength || size > 4096)
            throw std::runtime_error("Invalid puzzle cache record size");
        std::string record(size, '\0');
        std::ifstream file(path, std::ios::binary);
        if (!file.read(record.data(), record.size()))
            throw std::runtime_error("Could not read puzzle cache record");
        const auto data = record.substr(digestLength + 1);
        if (record[digestLength] != '\n' || record.substr(0, digestLength) != checksum(data))
            throw std::runtime_error("Puzzle cache checksum mismatch");

        std::istringstream in(data);
        in.imbue(std::locale::classic());
        std::string version, storedId;
        int difficulty, count;
        if (!(in >> version >> storedId >> difficulty >> count) || version != "KK1" ||
            storedId != id || count < 1 || count > n * n)
            throw std::runtime_error("Invalid puzzle cache header");

        std::vector<Cage> cages;
        for (int i = 0; i < count; ++i) {
            int op, target, length;
            if (!(in >> op >> target >> length) || length < 1 || length > n * n)
                throw std::runtime_error("Invalid cached cage");
            std::vector<Cell> cells(length);
            for (auto& cell : cells)
                if (!(in >> cell.loc.x >> cell.loc.y >> cell.value))
                    throw std::runtime_error("Invalid cached cell");
            cages.emplace_back(std::move(cells), target, static_cast<Operation>(op));
        }
        if (!(in >> std::ws).eof())
            throw std::runtime_error("Unexpected data in puzzle cache record");

        // Grid's constructor indexes the solution by coordinate, so validate first.
        const auto saved = static_cast<Difficulty>(difficulty);
        validate<S>(cages, saved);
        if (level)
            validateDifficulty(*level);
        return Puzzle<S>(std::move(cages), level.value_or(saved));
    }
};

} // namespace kenken::play
