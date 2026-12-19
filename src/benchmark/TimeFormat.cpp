#include "benchmark/TimeFormat.h"

#include <iomanip>
#include <locale>
#include <sstream>

namespace twosum {

std::string formatNumber(double value, int decimals) {
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << std::fixed << std::setprecision(decimals) << value;
    return os.str();
}

double fromNanoseconds(double ns, TimeUnit unit) {
    switch (unit) {
        case TimeUnit::Nanoseconds: return ns;
        case TimeUnit::Microseconds: return ns / 1e3;
        case TimeUnit::Milliseconds: return ns / 1e6;
    }
    return ns;
}

std::string unitSymbol(TimeUnit unit) {
    switch (unit) {
        case TimeUnit::Nanoseconds: return "ns";
        case TimeUnit::Microseconds: return "\u00B5s";
        case TimeUnit::Milliseconds: return "ms";
    }
    return "ns";
}

std::string formatDuration(double ns) {
    const char* micro = "\u00B5s";
    double value = ns;
    std::string unit = "ns";
    if (ns >= 1e9) { value = ns / 1e9; unit = "s"; }
    else if (ns >= 1e6) { value = ns / 1e6; unit = "ms"; }
    else if (ns >= 1e3) { value = ns / 1e3; unit = micro; }
    const int decimals = value >= 100 ? 0 : (value >= 10 ? 1 : 2);
    return formatNumber(value, decimals) + " " + unit;
}

}  // namespace twosum
