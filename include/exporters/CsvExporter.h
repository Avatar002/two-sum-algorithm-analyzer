#pragma once
// CSV export of benchmark measurements (no Qt dependency).

#include <string>

#include "benchmark/Benchmark.h"
#include "benchmark/TimeFormat.h"

namespace twosum {

struct CsvOptions {
    char delimiter = ',';
    bool utf8Bom = false;  // helps Excel recognise UTF-8
    TimeUnit unit = TimeUnit::Nanoseconds;
    int decimals = 3;
};

// RFC 4180 style quoting: fields containing the delimiter, a quote or a line break are quoted.
std::string csvEscape(const std::string& field, char delimiter);

// Two rows per dataset size (Brute Force, Hash Map) with every recorded trial.
// Columns: Dataset Size, Algorithm, Trial 1..Trial N (N = max(5, repetitions)),
// Average Time, Time Unit, Speedup (Hash Map row only), then Min, Max, Std Dev, Seed, Solution Position.
std::string benchmarkToCsv(const BenchmarkResult& result, const CsvOptions& options);

}  // namespace twosum
