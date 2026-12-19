#pragma once
// Benchmark engine (no Qt dependency; runs on any thread).

#include <atomic>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "algorithms/TwoSum.h"
#include "data/DatasetGenerator.h"

namespace twosum {

struct BenchmarkConfig {
    std::vector<std::size_t> sizes{100, 1000, 10000};
    int repetitions = 5;  // default and recommended university benchmark: 5 trials per algorithm
    std::uint32_t seed = 20240607;
    SolutionPlacement placement = SolutionPlacement::End;
    bool warmup = false;  // one extra, unrecorded run per algorithm before the recorded trials
};

struct TimingStats {
    double average = 0, median = 0, min = 0, max = 0, stddev = 0;  // nanoseconds
};
TimingStats computeStats(const std::vector<double>& samplesNs);

struct AlgorithmTiming {
    Algorithm algorithm = Algorithm::BruteForce;
    std::vector<double> trialsNs;  // every recorded measurement, in execution order
    TimingStats stats;
    TwoSumResult result;           // result of the last trial (consumed outside the timed region)
    bool resultValid = false;      // result is a mathematically valid pair
    bool belowTimerReliability = false;  // some trial was shorter than 10x the timer resolution
};

struct SizeBenchmark {
    std::size_t size = 0;
    Sum target = 0;
    std::size_t plantedFirst = 0, plantedSecond = 0;
    std::uint32_t seedUsed = 0;
    bool uniquePair = false;
    AlgorithmTiming bruteForce;
    AlgorithmTiming hashMap;
    double speedup = 0;  // Brute Force average / Hash Map average
};

struct BenchmarkResult {
    BenchmarkConfig config;
    std::vector<SizeBenchmark> sizes;  // completed dataset sizes only
    bool cancelled = false;
    std::string timestamp;   // local time, "YYYY-MM-DD HH:MM:SS"
    std::string buildType;   // "Release (optimised)" or "Debug (NOT optimised)"
    std::string compiler;
    double timerResolutionNs = 0;
    double totalSeconds = 0;  // wall time of the whole run
    bool allResultsValid() const;
};

struct BenchmarkProgress {
    std::size_t sizeIndex = 0, sizeCount = 0;
    std::size_t datasetSize = 0;
    Algorithm algorithm = Algorithm::BruteForce;
    int trial = 0;        // 1-based trial just finished (0 = dataset generation)
    int repetitions = 0;
    int stepsDone = 0, stepsTotal = 0;
    std::string message;
};

struct BenchmarkCallbacks {
    std::function<void(const BenchmarkProgress&)> onProgress;
    std::function<void(const SizeBenchmark&)> onSizeDone;
};

// Runs one algorithm once, timing only the solver call, and returns the elapsed nanoseconds.
// Uses exactly the same measurement path as the benchmark engine.
double measureOnce(Algorithm algorithm, const std::vector<Value>& nums, Sum target, TwoSumResult& result);

// Estimates the smallest time difference steady_clock can resolve (median of many ticks).
double estimateTimerResolutionNs();

std::string buildTypeDescription();
std::string compilerDescription();

// Validates a config; returns an empty string when it is usable.
std::string validateConfig(const BenchmarkConfig& config);

// Runs the full experiment. `cancel` is polled between trials; when it becomes true the run
// stops, the dataset size in progress is discarded and `cancelled` is set.
BenchmarkResult runBenchmark(const BenchmarkConfig& config, const BenchmarkCallbacks& callbacks,
                             const std::atomic<bool>& cancel);

}  // namespace twosum
