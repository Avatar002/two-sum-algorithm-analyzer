#pragma once
// Reproducible dataset generation for benchmarks and random tests.

#include <cstdint>
#include <string>
#include <vector>

#include "algorithms/TwoSum.h"

namespace twosum {

enum class SolutionPlacement { Start, Middle, End };

std::string placementName(SolutionPlacement p);

struct Dataset {
    std::vector<Value> values;
    Sum target = 0;
    std::size_t solutionFirst = 0;   // planted pair
    std::size_t solutionSecond = 0;
    std::uint32_t seedUsed = 0;      // seed that produced this dataset (may differ from the requested seed)
    bool uniquePair = false;         // exactly one pair in the array sums to `target`
};

// Uniform values in [lo, hi] built directly from std::mt19937 output (whose sequence is fixed
// by the C++ standard), so the same seed gives the same data on every compiler and platform.
std::vector<Value> generateRandomValues(std::size_t count, std::uint32_t seed, Value lo, Value hi);

// Array of `size` (>= 2) values over the full 32-bit range with a planted pair at the chosen
// position. The target is the pair's sum (a 64-bit number, often outside the 32-bit range).
// If the planted pair is not the only pair summing to the target, the next seed is tried.
Dataset generateBenchmarkDataset(std::size_t size, std::uint32_t seed, SolutionPlacement placement);

// Number of index pairs (i < j) summing to target, counting stops at `limit`.
std::size_t countPairs(const std::vector<Value>& values, Sum target, std::size_t limit = 2);

}  // namespace twosum
