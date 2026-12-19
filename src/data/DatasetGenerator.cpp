#include "data/DatasetGenerator.h"

#include <random>
#include <stdexcept>
#include <unordered_map>

namespace twosum {

std::string placementName(SolutionPlacement p) {
    switch (p) {
        case SolutionPlacement::Start: return "Start (best case for Brute Force)";
        case SolutionPlacement::Middle: return "Middle";
        case SolutionPlacement::End: return "End (worst case for Brute Force)";
    }
    return {};
}

std::vector<Value> generateRandomValues(std::size_t count, std::uint32_t seed, Value lo, Value hi) {
    std::mt19937 rng(seed);
    const std::uint64_t span = static_cast<std::uint64_t>(static_cast<std::int64_t>(hi) - lo) + 1;
    std::vector<Value> out(count);
    for (auto& v : out) v = static_cast<Value>(static_cast<std::int64_t>(lo) + static_cast<std::int64_t>(rng() % span));
    return out;
}

std::size_t countPairs(const std::vector<Value>& values, Sum target, std::size_t limit) {
    std::unordered_map<Value, std::size_t> earlier;  // value -> occurrences seen so far
    std::size_t pairs = 0;
    for (const Value v : values) {
        const Sum c = target - v;  // |target| <= ~4.3e9 for planted targets, so no overflow
        if (c >= kMinValue && c <= kMaxValue) {
            const auto it = earlier.find(static_cast<Value>(c));
            if (it != earlier.end()) {
                pairs += it->second;
                if (pairs >= limit) return pairs;
            }
        }
        ++earlier[v];
    }
    return pairs;
}

Dataset generateBenchmarkDataset(std::size_t size, std::uint32_t seed, SolutionPlacement placement) {
    if (size < 2) throw std::invalid_argument("benchmark dataset needs at least 2 elements");

    std::size_t first = 0;
    std::size_t second = 1;
    switch (placement) {
        case SolutionPlacement::Start: first = 0; second = 1; break;
        case SolutionPlacement::Middle: first = size / 2 - 1; second = size / 2; break;
        case SolutionPlacement::End: first = size - 2; second = size - 1; break;
    }

    Dataset d;
    constexpr int kMaxAttempts = 200;
    for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
        d.seedUsed = seed + static_cast<std::uint32_t>(attempt);
        d.values = generateRandomValues(size, d.seedUsed, kMinValue, kMaxValue);
        d.target = static_cast<Sum>(d.values[first]) + d.values[second];
        d.solutionFirst = first;
        d.solutionSecond = second;
        d.uniquePair = countPairs(d.values, d.target, 2) == 1;
        if (d.uniquePair) break;
    }
    return d;
}

}  // namespace twosum
