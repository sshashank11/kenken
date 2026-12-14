#pragma once

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace kenken::play::detail {

class WorkerPool {
    using Task = std::function<void()>;

public:
    WorkerPool(std::size_t workerCount, std::size_t queueCapacity)
        : queue_(queueCapacity)
    {
        if (workerCount == 0 || queueCapacity == 0)
            throw std::invalid_argument("Worker count and queue capacity must be positive");

        workers_.reserve(workerCount);
        try {
            for (std::size_t i = 0; i < workerCount; ++i)
                workers_.emplace_back([this] { run(); });
        } catch (...) {
            // Wake any threads already waiting before their jthreads join on unwind.
            close();
            throw;
        }
    }

    ~WorkerPool() { close(); }

    template <class F> auto submit(F task) { return enqueue(std::move(task), true).value(); }

    template <class F> auto trySubmit(F task) { return enqueue(std::move(task), false); }

    // Stop accepting requests. Workers finish everything already in the queue.
    void close()
    {
        {
            std::lock_guard lock(mutex_);
            closed_ = true;
        }
        ready_.notify_all();
        space_.notify_all();
    }

private:
    std::mutex mutex_;
    std::condition_variable ready_;
    std::condition_variable space_;
    std::vector<Task> queue_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
    bool closed_ = false;

    // Destroy these first so all workers join while the queue and mutex still exist.
    std::vector<std::jthread> workers_;

    template <class F>
    auto enqueue(F task, bool wait) -> std::optional<std::future<std::invoke_result_t<F&>>>
    {
        using Result = std::invoke_result_t<F&>;
        auto job = std::make_shared<std::packaged_task<Result()>>(std::move(task));
        auto result = job->get_future();
        Task runJob = [job = std::move(job)] { (*job)(); };

        std::unique_lock lock(mutex_);
        if (wait)
            space_.wait(lock, [this] { return closed_ || count_ < queue_.size(); });
        if (closed_)
            throw std::logic_error("The worker pool is closed");
        if (count_ == queue_.size())
            return std::nullopt;

        const std::size_t tail = (head_ + count_) % queue_.size();
        queue_[tail].swap(runJob);
        ++count_;
        lock.unlock();
        ready_.notify_one();
        return result;
    }

    void run()
    {
        for (;;) {
            Task task;
            {
                std::unique_lock lock(mutex_);
                ready_.wait(lock, [this] { return closed_ || count_ != 0; });
                if (count_ == 0)
                    return;

                task.swap(queue_[head_]);
                head_ = (head_ + 1) % queue_.size();
                --count_;
            }
            space_.notify_one();
            // packaged_task delivers both the result and any exception to the caller.
            task();
        }
    }
};

} // namespace kenken::play::detail
