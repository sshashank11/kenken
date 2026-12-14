#pragma once

#include <cstddef>
#include <cstdint>
#include <future>
#include <optional>
#include <random>
#include <stdexcept>

#include "../generator/GeneratorEasy.hpp"
#include "../generator/GeneratorMedium.hpp"
#include "../generator/GeneratorDifficult.hpp"
#include "Session.hpp"
#include "WorkerPool.hpp"

namespace kenken::play {

// One pool can serve all board sizes and difficulties at the same time.
class GenerationPool {
public:
    GenerationPool(std::size_t workerCount, std::size_t queueCapacity)
        : workers_(workerCount, queueCapacity)
    {
    }

    // Wait for a free queue slot. Generation itself happens on a worker.
    template <PuzzleSize S>
    std::future<Session<S>> submit(Difficulty difficulty, std::optional<std::uint32_t> seed = {})
    {
        return workers_.submit(request<S>(difficulty, seed));
    }

    // For UI event handlers, return nullopt if the queue is already full.
    template <PuzzleSize S>
    std::optional<std::future<Session<S>>> trySubmit(Difficulty difficulty,
                                                     std::optional<std::uint32_t> seed = {})
    {
        return workers_.trySubmit(request<S>(difficulty, seed));
    }

    void close() { workers_.close(); }

private:
    detail::WorkerPool workers_;

    template <PuzzleSize S>
    static auto request(Difficulty difficulty, std::optional<std::uint32_t> seed)
    {
        return [difficulty, seed] {
            // Seeded requests are reproducible regardless of which worker takes them.
            if (seed) {
                std::mt19937 rng(*seed);
                return generate<S>(difficulty, rng);
            }
            return generate<S>(difficulty, workerRandom());
        };
    }

    static std::mt19937& workerRandom()
    {
        thread_local std::mt19937 rng(std::random_device{}());
        return rng;
    }

    template <PuzzleSize S> static Session<S> generate(Difficulty difficulty, std::mt19937& rng)
    {
        switch (difficulty) {
        case Difficulty::Easy:
            return Session<S>(GeneratorEasy<S>{}.generate(rng));
        case Difficulty::Medium:
            return Session<S>(GeneratorMedium<S>{}.generate(rng));
        case Difficulty::Difficult:
            return Session<S>(GeneratorDifficult<S>{}.generate(rng));
        }
        throw std::invalid_argument("Unknown puzzle difficulty");
    }
};

} // namespace kenken::play
