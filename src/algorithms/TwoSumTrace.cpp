#include "algorithms/TwoSumTrace.h"

#include <unordered_map>
#include <utility>

namespace twosum {
namespace {

std::string str(long long v) { return std::to_string(v); }
std::string idx(std::size_t v) { return std::to_string(v); }

std::string describeMap(const std::vector<std::pair<Value, std::size_t>>& order) {
    constexpr std::size_t kMaxShown = 10;
    std::string s = "{";
    for (std::size_t k = 0; k < order.size() && k < kMaxShown; ++k) {
        if (k) s += ", ";
        s += str(order[k].first) + " -> " + idx(order[k].second);
    }
    if (order.size() > kMaxShown) s += ", ... (" + idx(order.size()) + " entries)";
    return s + "}";
}

}  // namespace

Trace traceBruteForce(const std::vector<Value>& nums, Sum target, std::size_t maxSteps) {
    Trace t;
    const std::size_t n = nums.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        for (std::size_t j = i + 1; j < n; ++j) {
            const Sum sum = static_cast<Sum>(nums[i]) + nums[j];
            const bool hit = sum == target;
            if (t.steps.size() < maxSteps) {
                TraceStep s;
                s.action = "i=" + idx(i) + ", j=" + idx(j) + ":  " + str(nums[i]) + " + " + str(nums[j]) + " = " +
                           str(sum) + (hit ? "  ==  target" : "  !=  target");
                s.matched = hit;
                t.steps.push_back(std::move(s));
            } else {
                t.truncated = true;
            }
            if (hit) {
                t.result.found = true;
                t.result.firstIndex = i;
                t.result.secondIndex = j;
                t.result.firstValue = nums[i];
                t.result.secondValue = nums[j];
                return t;
            }
        }
    }
    return t;
}

Trace traceHashMap(const std::vector<Value>& nums, Sum target, std::size_t maxSteps) {
    Trace t;
    std::unordered_map<Value, std::size_t> seen;
    std::vector<std::pair<Value, std::size_t>> order;  // insertion order, for display
    for (std::size_t i = 0; i < nums.size(); ++i) {
        // Targets beyond +-2^62 can never be reached by two 32-bit values; skip the subtraction there.
        constexpr Sum kSafe = Sum{1} << 62;
        const bool safe = target > -kSafe && target < kSafe;
        const Sum complement = safe ? target - nums[i] : 0;
        const bool inRange = safe && complement >= kMinValue && complement <= kMaxValue;
        const auto it = inRange ? seen.find(static_cast<Value>(complement)) : seen.end();
        const bool hit = it != seen.end();
        if (t.steps.size() < maxSteps) {
            TraceStep s;
            s.action = "i=" + idx(i) + ":  nums[" + idx(i) + "] = " + str(nums[i]) + ",  complement = " + str(target) +
                       " - " + str(nums[i]) + " = " + str(complement) +
                       (hit ? "  ->  found in map at index " + idx(it->second) : "  ->  not in map, store it");
            s.state = "map = " + describeMap(order);
            s.matched = hit;
            t.steps.push_back(std::move(s));
        } else {
            t.truncated = true;
        }
        if (hit) {
            t.result.found = true;
            t.result.firstIndex = it->second;
            t.result.secondIndex = i;
            t.result.firstValue = nums[it->second];
            t.result.secondValue = nums[i];
            return t;
        }
        if (seen.emplace(nums[i], i).second) order.emplace_back(nums[i], i);
    }
    return t;
}

}  // namespace twosum
