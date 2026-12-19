#include "exporters/CsvExporter.h"

#include <algorithm>

namespace twosum {

std::string csvEscape(const std::string& field, char delimiter) {
    const bool needsQuotes = field.find(delimiter) != std::string::npos || field.find('"') != std::string::npos ||
                             field.find('\n') != std::string::npos || field.find('\r') != std::string::npos;
    if (!needsQuotes) return field;
    std::string out = "\"";
    for (char c : field) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

std::string benchmarkToCsv(const BenchmarkResult& result, const CsvOptions& o) {
    const int trialColumns = std::max(5, result.config.repetitions);
    std::string out;
    if (o.utf8Bom) out += "\xEF\xBB\xBF";

    auto addRow = [&](const std::vector<std::string>& fields) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (i) out += o.delimiter;
            out += csvEscape(fields[i], o.delimiter);
        }
        out += "\r\n";
    };
    auto num = [&](double ns) { return formatNumber(fromNanoseconds(ns, o.unit), o.decimals); };

    std::vector<std::string> header{"Dataset Size", "Algorithm"};
    for (int t = 1; t <= trialColumns; ++t) header.push_back("Trial " + std::to_string(t));
    for (const char* h : {"Average Time", "Time Unit", "Speedup", "Min", "Max", "Std Dev", "Seed", "Solution Position"})
        header.push_back(h);
    addRow(header);

    auto writeRow = [&](const SizeBenchmark& sb, const AlgorithmTiming& t, bool isHash) {
        std::vector<std::string> row{std::to_string(sb.size), algorithmName(t.algorithm)};
        for (int k = 0; k < trialColumns; ++k)
            row.push_back(k < static_cast<int>(t.trialsNs.size()) ? num(t.trialsNs[static_cast<std::size_t>(k)]) : "");
        row.push_back(num(t.stats.average));
        row.push_back(unitSymbol(o.unit));
        row.push_back(isHash ? formatNumber(sb.speedup, 2) : "");
        row.push_back(num(t.stats.min));
        row.push_back(num(t.stats.max));
        row.push_back(num(t.stats.stddev));
        row.push_back(std::to_string(sb.seedUsed));
        row.push_back(placementName(result.config.placement));
        addRow(row);
    };
    for (const auto& sb : result.sizes) {
        writeRow(sb, sb.bruteForce, false);
        writeRow(sb, sb.hashMap, true);
    }
    return out;
}

}  // namespace twosum
