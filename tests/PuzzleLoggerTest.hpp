#pragma once

#include <cxxtest/TestSuite.h>
#include "../play/AttemptTimer.hpp"
#include "../play/PuzzleLogger.hpp"

using namespace std::chrono_literals;

class PuzzleLoggerTest : public CxxTest::TestSuite {
public:
    void testFormatsTotalMinutes()
    {
        using kenken::play::formatTime;
        TS_ASSERT_EQUALS(formatTime(127045ms), "02:07:045");
        TS_ASSERT_EQUALS(formatTime(3600000ms), "60:00:000");
        TS_ASSERT_EQUALS(formatTime(0ms), "00:00:000");
        TS_ASSERT_EQUALS(kenken::play::parseTime("02:07:045").value(), 127045ms);
        TS_ASSERT_EQUALS(kenken::play::parseTime("100:00:001").value(), 6000001ms);
        TS_ASSERT(!kenken::play::parseTime("02:61:000"));
        TS_ASSERT(!kenken::play::parseTime("2:07"));
    }

    void testLogsEveryAttemptNewestFirst()
    {
        kenken::play::PuzzleLogger log(":memory:");
        log.log("x5gXUTVCC2", 5, Difficulty::Medium, 98254ms);
        log.log("x4v4WQecNk", 4, Difficulty::Easy, 46112ms);
        log.log("x5gXUTVCC2", 5, Difficulty::Medium, 72508ms);

        const auto all = log.history();
        TS_ASSERT_EQUALS(all.size(), 3u);
        TS_ASSERT_EQUALS(all[0].puzzleId, "x5gXUTVCC2");
        TS_ASSERT_EQUALS(all[0].time, "01:12:508");
        TS_ASSERT_EQUALS(all[1].difficulty, "Easy");
        TS_ASSERT_EQUALS(all[2].time, "01:38:254");

        const auto medium = log.recent(5, Difficulty::Medium);
        TS_ASSERT_EQUALS(medium.size(), 2u);
        TS_ASSERT_EQUALS(log.best(5, Difficulty::Medium).value(), 72508ms);
        TS_ASSERT(!log.best(6, Difficulty::Medium));
    }

    void testBestComparesDurationsNotText()
    {
        kenken::play::PuzzleLogger log(":memory:");
        log.log("x4aaaaaaaa", 4, Difficulty::Easy, 6000000ms); // 100:00:000 sorts first as text
        log.log("x4bbbbbbbb", 4, Difficulty::Easy, 5999999ms);
        TS_ASSERT_EQUALS(log.best(4, Difficulty::Easy).value(), 5999999ms);
    }

    void testRecentKeepsTheLatestSix()
    {
        kenken::play::PuzzleLogger log(":memory:");
        for (int i = 0; i < 8; ++i)
            log.log("x6P5qECG8Q", 6, Difficulty::Difficult, std::chrono::milliseconds{1000 + i});
        const auto rows = log.recent(6, Difficulty::Difficult);
        TS_ASSERT_EQUALS(rows.size(), 6u);
        TS_ASSERT_EQUALS(rows.front().time, "00:01:007");
    }

    void testTimerFinishesOnce()
    {
        kenken::play::AttemptTimer timer;
        const auto t0 = kenken::play::AttemptTimer::Clock::now();
        TS_ASSERT(!timer.finish(t0));
        timer.start(t0);
        TS_ASSERT(timer.running());
        TS_ASSERT_EQUALS(timer.elapsed(t0 + 1500ms), 1500ms);
        TS_ASSERT(timer.finish(t0 + 2000ms));
        TS_ASSERT(!timer.finish(t0 + 9000ms));
        TS_ASSERT_EQUALS(timer.elapsed(t0 + 9000ms), 2000ms);
        timer.start(t0 + 10s);
        TS_ASSERT(timer.running());
    }
};
