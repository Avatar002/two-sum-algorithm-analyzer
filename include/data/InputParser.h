#pragma once
// Parsing and validation of user-typed arrays and targets.

#include <string>
#include <vector>

#include "algorithms/TwoSum.h"

namespace twosum {

struct ArrayParseResult {
    bool ok = false;
    std::vector<Value> values;
    std::string error;  // human readable, set when !ok
};

struct TargetParseResult {
    bool ok = false;
    Sum target = 0;
    std::string error;
};

// Accepts comma, semicolon, space, tab or newline separated integers, optionally wrapped in
// one pair of [ ]. "[]" is a valid empty array. Arabic-Indic digits and the Arabic comma are
// normalised. Each value must fit in a 32-bit signed integer.
ArrayParseResult parseValueList(const std::string& text, std::size_t maxCount = 20000);

// A single signed 64-bit integer.
TargetParseResult parseTarget(const std::string& text);

struct SizeListParseResult {
    bool ok = false;
    std::vector<std::size_t> sizes;  // ascending, without duplicates
    std::string error;
};

// Dataset sizes for the benchmark: comma or space separated integers in [2, maxSize].
SizeListParseResult parseSizeList(const std::string& text, std::size_t maxSize = 100000);

// Formats like "-12,345" for display.
std::string formatWithSeparators(long long value);

}  // namespace twosum
