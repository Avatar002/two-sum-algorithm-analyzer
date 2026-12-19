#pragma once
// Step-by-step traces of both algorithms, used only for teaching (Solver and
// Comparison pages). They are NOT used for timing.

#include <string>
#include <vector>

#include "algorithms/TwoSum.h"

namespace twosum {

struct TraceStep {
    std::string action;  // what the algorithm does in this step
    std::string state;   // relevant state after the step (hash map content, or empty)
    bool matched = false;
};

struct Trace {
    std::vector<TraceStep> steps;
    bool truncated = false;  // true when maxSteps was reached
    TwoSumResult result;
};

Trace traceBruteForce(const std::vector<Value>& nums, Sum target, std::size_t maxSteps = 400);
Trace traceHashMap(const std::vector<Value>& nums, Sum target, std::size_t maxSteps = 400);

}  // namespace twosum
