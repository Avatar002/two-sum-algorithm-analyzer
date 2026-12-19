#include "benchmark/Benchmark.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>

namespace twosum {
namespace {

using Clock = std::chrono::steady_clock;

// Prevents the optimiser from discarding a computed value or caching it across iterations.
template <class T>
inline void doNotOptimize(const T& value) {
#if defined(__GNUC__) || defined(__clang__)
    const void* p = &value;
    asm volatile("" : : "r"(p) : "memory");
#else
    static volatile const void* sink;
    sink = &value;
    std::atomic_signal_fence(std::memory_order_seq_cst);
#endif
}

using SolverFn = TwoSumResult (*)(const std::vector<Value>&, Sum);

// One timed execution. Only the solver call sits between the two clock reads.
double timeOnce(SolverFn fn, const std::vector<Value>& data, Sum target, TwoSumResult& out) {
    doNotOptimize(data.data());
    const auto t0 = Clock::now();
    TwoSumResult r = fn(data, target);
    const auto t1 = Clock::now();
    doNotOptimize(r);  // result is consumed after the clock has stopped
    out = r;
    return std::chrono::duration<double, std::nano>(t1 - t0).count();
}

std::string nowString() {
    const std::time_t t = std::time(nullptr);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}

}  // namespace

TimingStats computeStats(const std::vector<double>& s) {
    TimingStats st;
    if (s.empty()) return st;
    double sum = 0;
    for (double v : s) sum += v;
    st.average = sum / static_cast<double>(s.size());
    st.min = *std::min_element(s.begin(), s.end());
    st.max = *std::max_element(s.begin(), s.end());
    std::vector<double> sorted(s);
    std::sort(sorted.begin(), sorted.end());
    const std::size_t n = sorted.size();
    st.median = n % 2 ? sorted[n / 2] : (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
    if (n > 1) {
        double sq = 0;
        for (double v : s) sq += (v - st.average) * (v - st.average);
        st.stddev = std::sqrt(sq / static_cast<double>(n - 1));  // sample standard deviation
    }
    return st;
}

bool BenchmarkResult::allResultsValid() const {
    for (const auto& s : sizes)
        if (!s.bruteForce.resultValid || !s.hashMap.resultValid) return false;
    return true;
}

double measureOnce(Algorithm algorithm, const std::vector<Value>& nums, Sum target, TwoSumResult& result) {
    return timeOnce(algorithm == Algorithm::BruteForce ? &solveBruteForce : &solveHashMap, nums, target, result);
}

double estimateTimerResolutionNs() {
    std::vector<double> ticks;
    for (int k = 0; k < 200; ++k) {
        const auto t0 = Clock::now();
        auto t1 = Clock::now();
        while (t1 == t0) t1 = Clock::now();
        ticks.push_back(std::chrono::duration<double, std::nano>(t1 - t0).count());
    }
    std::sort(ticks.begin(), ticks.end());
    return ticks[ticks.size() / 2];
}

std::string buildTypeDescription() {
#ifdef NDEBUG
    return "Release (optimised)";
#else
    return "Debug (NOT optimised - timings are not representative)";
#endif
}

std::string compilerDescription() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER);
#else
    return "unknown compiler";
#endif
}

std::string validateConfig(const BenchmarkConfig& c) {
    if (c.sizes.empty()) return "Select at least one dataset size.";
    for (auto s : c.sizes) {
        if (s < 2) return "Dataset sizes must be at least 2.";
        if (s > 100000) return "Dataset sizes above 100,000 are not supported (Brute Force would take too long).";
    }
    if (c.repetitions < 1 || c.repetitions > 50) return "Repetitions must be between 1 and 50.";
    return {};
}

BenchmarkResult runBenchmark(const BenchmarkConfig& config, const BenchmarkCallbacks& cb,
                             const std::atomic<bool>& cancel) {
    BenchmarkResult out;
    out.config = config;
    out.timestamp = nowString();
    out.buildType = buildTypeDescription();
    out.compiler = compilerDescription();
    out.timerResolutionNs = estimateTimerResolutionNs();

    const auto runStart = Clock::now();
    const int reps = config.repetitions;
    const int perSize = 2 * reps;
    const int stepsTotal = perSize * static_cast<int>(config.sizes.size());
    int stepsDone = 0;

    auto report = [&](std::size_t si, std::size_t size, Algorithm alg, int trial, const std::string& msg) {
        if (!cb.onProgress) return;
        BenchmarkProgress p;
        p.sizeIndex = si;
        p.sizeCount = config.sizes.size();
        p.datasetSize = size;
        p.algorithm = alg;
        p.trial = trial;
        p.repetitions = reps;
        p.stepsDone = stepsDone;
        p.stepsTotal = stepsTotal;
        p.message = msg;
        cb.onProgress(p);
    };

    for (std::size_t si = 0; si < config.sizes.size(); ++si) {
        if (cancel.load()) { out.cancelled = true; break; }
        const std::size_t size = config.sizes[si];
        report(si, size, Algorithm::BruteForce, 0, "Generating dataset");

        // Dataset generation is deliberately outside every timed region.
        const Dataset data = generateBenchmarkDataset(size, config.seed + static_cast<std::uint32_t>(size), config.placement);

        SizeBenchmark sb;
        sb.size = size;
        sb.target = data.target;
        sb.plantedFirst = data.solutionFirst;
        sb.plantedSecond = data.solutionSecond;
        sb.seedUsed = data.seedUsed;
        sb.uniquePair = data.uniquePair;

        bool aborted = false;
        auto runAlgorithm = [&](Algorithm alg, SolverFn fn, AlgorithmTiming& t) {
            t.algorithm = alg;
            if (config.warmup) {
                TwoSumResult discard;
                (void)timeOnce(fn, data.values, data.target, discard);
            }
        };

        auto runTrial = [&](Algorithm alg, SolverFn fn, AlgorithmTiming& t, int trial) {
            if (cancel.load()) { aborted = true; return; }
            TwoSumResult r;
            const double ns = timeOnce(fn, data.values, data.target, r);
            t.trialsNs.push_back(ns);
            t.result = r;
            ++stepsDone;
            report(si, size, alg, trial, algorithmName(alg));
        };

        runAlgorithm(Algorithm::BruteForce, &solveBruteForce, sb.bruteForce);
        runAlgorithm(Algorithm::HashMap, &solveHashMap, sb.hashMap);

        // Alternate the first algorithm by trial to reduce systematic cache and scheduler bias.
        // Both algorithms always receive the same data and target.
        for (int trial = 1; trial <= reps && !aborted; ++trial) {
            if ((trial + static_cast<int>(si)) % 2 == 1) {
                runTrial(Algorithm::BruteForce, &solveBruteForce, sb.bruteForce, trial);
                if (!aborted) runTrial(Algorithm::HashMap, &solveHashMap, sb.hashMap, trial);
            } else {
                runTrial(Algorithm::HashMap, &solveHashMap, sb.hashMap, trial);
                if (!aborted) runTrial(Algorithm::BruteForce, &solveBruteForce, sb.bruteForce, trial);
            }
        }

        auto finalizeAlgorithm = [&](AlgorithmTiming& t) {
            t.stats = computeStats(t.trialsNs);
            t.resultValid = isValidPair(data.values, data.target, t.result);
            for (double v : t.trialsNs)
                if (v < 10.0 * out.timerResolutionNs) t.belowTimerReliability = true;
        };

        finalizeAlgorithm(sb.bruteForce);
        finalizeAlgorithm(sb.hashMap);
        if (aborted) { out.cancelled = true; break; }

        sb.speedup = sb.hashMap.stats.average > 0 ? sb.bruteForce.stats.average / sb.hashMap.stats.average : 0.0;
        out.sizes.push_back(sb);
        if (cb.onSizeDone) cb.onSizeDone(out.sizes.back());
    }

    out.totalSeconds = std::chrono::duration<double>(Clock::now() - runStart).count();
    return out;
}

}  // namespace twosum
