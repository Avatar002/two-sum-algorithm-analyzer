#pragma once
// Core Two Sum algorithms (no Qt dependency).

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace twosum {

using Value = std::int32_t;  // array element type
using Sum = std::int64_t;    // sums and targets: wide enough that a + b never overflows

inline constexpr Value kMinValue = std::numeric_limits<Value>::min();
inline constexpr Value kMaxValue = std::numeric_limits<Value>::max();

enum class Algorithm { BruteForce, HashMap };

// Result shared by both algorithms. When found, firstIndex < secondIndex.
struct TwoSumResult {
    bool found = false;
    std::size_t firstIndex = 0;
    std::size_t secondIndex = 0;
    Value firstValue = 0;
    Value secondValue = 0;
};

// Pair selection rules (documented, deterministic):
//  * Brute Force returns the first pair in (i, j) lexicographic order,
//    i.e. the smallest first index, then the smallest second index.
//  * Hash Map returns the first pair completed by the left-to-right scan,
//    i.e. the smallest second index, using the earliest index of the complement value.
// When several valid pairs exist the two algorithms may therefore return different,
// equally valid pairs.
TwoSumResult solveBruteForce(const std::vector<Value>& nums, Sum target);
TwoSumResult solveHashMap(const std::vector<Value>& nums, Sum target);
TwoSumResult solve(Algorithm algorithm, const std::vector<Value>& nums, Sum target);

// True when `result` is a mathematically valid answer for (nums, target):
// two different valid indices whose values (read from nums) sum to the target.
bool isValidPair(const std::vector<Value>& nums, Sum target, const TwoSumResult& result);

std::string algorithmName(Algorithm algorithm);
std::string algorithmTimeComplexity(Algorithm algorithm);
std::string algorithmSpaceComplexity(Algorithm algorithm);

}  // namespace twosum
