#pragma once
// Time unit helpers shared by the GUI, CSV exporter and report.

#include <string>

namespace twosum {

enum class TimeUnit { Nanoseconds, Microseconds, Milliseconds };

double fromNanoseconds(double ns, TimeUnit unit);
std::string unitSymbol(TimeUnit unit);  // "ns", "\u00B5s" (UTF-8), "ms"

// Human readable duration in the most suitable unit: "412 ns", "3.52 \u00B5s", "1.84 ms", "2.31 s".
std::string formatDuration(double ns);

// Number with `decimals` digits, always using '.' as decimal separator.
std::string formatNumber(double value, int decimals);

}  // namespace twosum
