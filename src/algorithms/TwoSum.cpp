#include "algorithms/TwoSum.h"

#include <unordered_map>

namespace twosum {
namespace {

TwoSumResult makeResult(const std::vector<Value>& nums, std::size_t i, std::size_t j) {
    TwoSumResult r;
    r.found = true;
    r.firstIndex = i;
    r.secondIndex = j;
    r.firstValue = nums[i];
    r.secondValue = nums[j];
    return r;
}

// complement = target - value, but only if it is representable as a Value.
// Values are 32-bit, so a complement outside that range can never be in the array.
// The explicit checks keep the 64-bit subtraction itself free of overflow.
bool complementOf(Sum target, Value value, Value& complement) {
    if (value >= 0) {
        if (target < std::numeric_limits<Sum>::min() + value) return false;
    } else {
        if (target > std::numeric_limits<Sum>::max() + value) return false;
    }
    const Sum c = target - value;
    if (c < kMinValue || c > kMaxValue) return false;
    complement = static_cast<Value>(c);
    return true;
}

}  // namespace

TwoSumResult solveBruteForce(const std::vector<Value>& nums, Sum target) {
    const std::size_t n = nums.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        const Sum a = nums[i];
        for (std::size_t j = i + 1; j < n; ++j) {
            if (a + nums[j] == target) return makeResult(nums, i, j);
        }
    }
    return {};
}

TwoSumResult solveHashMap(const std::vector<Value>& nums, Sum target) {
    std::unordered_map<Value, std::size_t> seen;  // value -> earliest index
    for (std::size_t i = 0; i < nums.size(); ++i) {
        Value complement = 0;
        if (complementOf(target, nums[i], complement)) {
            const auto it = seen.find(complement);
            if (it != seen.end()) return makeResult(nums, it->second, i);
        }
        seen.emplace(nums[i], i);  // emplace never overwrites: the earliest index is kept
    }
    return {};
}

TwoSumResult solve(Algorithm algorithm, const std::vector<Value>& nums, Sum target) {
    return algorithm == Algorithm::BruteForce ? solveBruteForce(nums, target)
                                              : solveHashMap(nums, target);
}

bool isValidPair(const std::vector<Value>& nums, Sum target, const TwoSumResult& r) {
    if (!r.found) return false;
    if (r.firstIndex >= nums.size() || r.secondIndex >= nums.size()) return false;
    if (r.firstIndex == r.secondIndex) return false;
    if (nums[r.firstIndex] != r.firstValue || nums[r.secondIndex] != r.secondValue) return false;
    return static_cast<Sum>(r.firstValue) + r.secondValue == target;
}

std::string algorithmName(Algorithm a) {
    return a == Algorithm::BruteForce ? "Brute Force" : "Hash Map";
}
std::string algorithmTimeComplexity(Algorithm a) {
    return a == Algorithm::BruteForce ? "O(n^2)" : "O(n) average";
}
std::string algorithmSpaceComplexity(Algorithm a) {
    return a == Algorithm::BruteForce ? "O(1)" : "O(n)";
}

}  // namespace twosum
