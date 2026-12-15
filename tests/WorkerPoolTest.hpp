#pragma once

#include <chrono>
#include <future>
#include <stdexcept>
#include <cxxtest/TestSuite.h>
#include "../play/WorkerPool.hpp"

class WorkerPoolTest : public CxxTest::TestSuite {
    using WorkerPool = kenken::play::detail::WorkerPool;
    static constexpr auto timeout = std::chrono::seconds(5);

    static auto heldTask(std::promise<void>& started, std::shared_future<void> gate)
    {
        return [&started, gate] {
            started.set_value();
            gate.wait();
        };
    }

public:
    void testRejectsZeroWorkersOrCapacity()
    {
        TS_ASSERT_THROWS(WorkerPool(0, 1), const std::invalid_argument&);
        TS_ASSERT_THROWS(WorkerPool(1, 0), const std::invalid_argument&);
    }

    void testTwoWorkersRunTogetherAndOnlyOneMoreTaskFits()
    {
        std::promise<void> firstStarted, secondStarted;
        WorkerPool pool(2, 1);
        std::promise<void> release;
        const auto gate = release.get_future().share();
        auto first = pool.submit(heldTask(firstStarted, gate));
        auto second = pool.submit(heldTask(secondStarted, gate));

        // Neither task can finish until both workers have reported starting.
        const auto a = firstStarted.get_future().wait_for(timeout);
        const auto b = secondStarted.get_future().wait_for(timeout);
        auto queued = pool.trySubmit([] { return 42; });
        auto overflow = pool.trySubmit([] {});
        release.set_value();

        TS_ASSERT(a == std::future_status::ready);
        TS_ASSERT(b == std::future_status::ready);
        TS_ASSERT(!overflow);
        first.get();
        second.get();
        TS_ASSERT_EQUALS(queued.value().get(), 42);
    }

    void testCloseWakesProducerAndDrainsAcceptedTasks()
    {
        std::future<int> queued;
        {
            std::promise<void> started, submitting;
            WorkerPool pool(1, 1);
            std::promise<void> release;
            auto running = pool.submit(heldTask(started, release.get_future().share()));
            started.get_future().wait();
            queued = pool.submit([] { return 7; });

            auto producer = std::async(std::launch::async, [&] {
                submitting.set_value();
                return pool.submit([] {});
            });
            submitting.get_future().wait();
            pool.close();
            pool.close();
            const auto status = producer.wait_for(timeout);
            release.set_value();

            TS_ASSERT(status == std::future_status::ready);
            TS_ASSERT_THROWS((void)producer.get(), const std::logic_error&);
            TS_ASSERT_THROWS(pool.trySubmit([] {}), const std::logic_error&);
            running.get();
        }
        TS_ASSERT_EQUALS(queued.get(), 7);
    }

    void testTaskExceptionReachesCallerAndWorkerKeepsRunning()
    {
        WorkerPool pool(1, 1);
        auto failed = pool.submit([] { throw std::runtime_error("generation failed"); });
        TS_ASSERT_THROWS((void)failed.get(), const std::runtime_error&);
        auto next = pool.submit([] { return 9; });
        TS_ASSERT_EQUALS(next.get(), 9);
    }
};
