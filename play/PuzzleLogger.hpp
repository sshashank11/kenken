#pragma once

#include <chrono>
#include <cstdio>
#include <format>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <sqlite3.h>

#include "../model/Difficulty.hpp"

namespace kenken::play {

inline const char* difficultyName(Difficulty level)
{
    switch (level) {
    case Difficulty::Easy:
        return "Easy";
    case Difficulty::Medium:
        return "Medium";
    case Difficulty::Difficult:
        return "Difficult";
    }
    throw std::invalid_argument("Unknown puzzle difficulty");
}

// MM:SS:mmm with total minutes, so a one-hour solve reads 60:00:000.
inline std::string formatTime(std::chrono::milliseconds elapsed)
{
    const auto ms = elapsed.count();
    return std::format("{:02}:{:02}:{:03}", ms / 60000, ms / 1000 % 60, ms % 1000);
}

inline std::optional<std::chrono::milliseconds> parseTime(const std::string& text)
{
    long long minutes;
    int seconds, millis, used = 0;
    if (std::sscanf(text.c_str(), "%lld:%2d:%3d%n", &minutes, &seconds, &millis, &used) != 3 ||
        used != static_cast<int>(text.size()) || minutes < 0 || seconds < 0 || seconds > 59 ||
        millis < 0)
        return std::nullopt;
    return std::chrono::milliseconds{(minutes * 60 + seconds) * 1000 + millis};
}

// One row per completed attempt. A puzzle ID can appear more than once.
struct LogRow {
    std::string puzzleId;
    int size;
    std::string difficulty;
    std::string time;
};

// Owns one SQLite connection. Use it from the UI thread only.
class PuzzleLogger {
public:
    explicit PuzzleLogger(const std::string& path)
    {
        if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
            const std::string message = db_ ? sqlite3_errmsg(db_) : "out of memory";
            sqlite3_close(db_);
            throw std::runtime_error("Could not open puzzle log: " + message);
        }
        const int rc = sqlite3_exec(db_,
                           "CREATE TABLE IF NOT EXISTS puzzle_log ("
                           " attempt_id INTEGER PRIMARY KEY,"
                           " puzzle_id  TEXT NOT NULL,"
                           " size       INTEGER NOT NULL CHECK (size IN (4, 5, 6)),"
                           " difficulty TEXT NOT NULL"
                           "   CHECK (difficulty IN ('Easy', 'Medium', 'Difficult')),"
                           " time       TEXT NOT NULL)",
                           nullptr, nullptr, nullptr);
        if (rc != SQLITE_OK) {
            const std::string message = sqlite3_errmsg(db_);
            sqlite3_close(db_);
            throw std::runtime_error("Could not create puzzle log: " + message);
        }
    }

    PuzzleLogger(const PuzzleLogger&) = delete;
    PuzzleLogger& operator=(const PuzzleLogger&) = delete;
    ~PuzzleLogger() { sqlite3_close(db_); }

    void log(const std::string& puzzleId, std::size_t size, Difficulty level,
             std::chrono::milliseconds elapsed)
    {
        Statement s(db_, "INSERT INTO puzzle_log (puzzle_id, size, difficulty, time)"
                         " VALUES (?, ?, ?, ?)");
        const auto time = formatTime(elapsed);
        sqlite3_bind_text(s.get(), 1, puzzleId.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(s.get(), 2, static_cast<int>(size));
        sqlite3_bind_text(s.get(), 3, difficultyName(level), -1, SQLITE_STATIC);
        sqlite3_bind_text(s.get(), 4, time.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(s.get()) != SQLITE_DONE)
            fail();
    }

    // Every attempt, newest first.
    std::vector<LogRow> history() const
    {
        Statement s(db_, "SELECT puzzle_id, size, difficulty, time FROM puzzle_log"
                         " ORDER BY attempt_id DESC");
        return rows(s);
    }

    // Matching attempts, newest first. A negative limit returns all of them.
    std::vector<LogRow> recent(std::size_t size, Difficulty level, int limit = 6) const
    {
        Statement s(db_, "SELECT puzzle_id, size, difficulty, time FROM puzzle_log"
                         " WHERE size = ? AND difficulty = ? ORDER BY attempt_id DESC LIMIT ?");
        sqlite3_bind_int(s.get(), 1, static_cast<int>(size));
        sqlite3_bind_text(s.get(), 2, difficultyName(level), -1, SQLITE_STATIC);
        sqlite3_bind_int(s.get(), 3, limit);
        return rows(s);
    }

    // Text order breaks once minutes pass 99, so compare durations numerically.
    std::optional<std::chrono::milliseconds> best(std::size_t size, Difficulty level) const
    {
        std::optional<std::chrono::milliseconds> result;
        for (const auto& row : recent(size, level, -1))
            if (auto time = parseTime(row.time); time && (!result || *time < *result))
                result = time;
        return result;
    }

private:
    sqlite3* db_ = nullptr;

    class Statement {
    public:
        Statement(sqlite3* db, const char* sql)
        {
            if (sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr) != SQLITE_OK)
                throw std::runtime_error(std::string("Puzzle log query failed: ") +
                                         sqlite3_errmsg(db));
        }
        Statement(const Statement&) = delete;
        Statement& operator=(const Statement&) = delete;
        ~Statement() { sqlite3_finalize(stmt_); }
        sqlite3_stmt* get() const { return stmt_; }

    private:
        sqlite3_stmt* stmt_ = nullptr;
    };

    std::vector<LogRow> rows(const Statement& s) const
    {
        std::vector<LogRow> result;
        int rc;
        while ((rc = sqlite3_step(s.get())) == SQLITE_ROW) {
            const auto text = [&](int column) {
                return std::string(reinterpret_cast<const char*>(sqlite3_column_text(s.get(), column)));
            };
            result.push_back({text(0), sqlite3_column_int(s.get(), 1), text(2), text(3)});
        }
        if (rc != SQLITE_DONE)
            fail();
        return result;
    }

    [[noreturn]] void fail() const
    {
        throw std::runtime_error(std::string("Puzzle log error: ") + sqlite3_errmsg(db_));
    }
};

} // namespace kenken::play
