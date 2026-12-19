#pragma once
// Builds the four benchmark charts from real measurements.

#include <QChart>
#include <QImage>
#include <QString>

#include "Theme.h"
#include "benchmark/Benchmark.h"

namespace gui {

enum class ChartKind {
    TrialTimes,         // every recorded trial of one dataset size, Brute Force vs Hash Map
    TimeVsSize,         // average time versus dataset size (log-log)
    AverageComparison,  // average time per dataset size, side by side
    SpeedupComparison   // Brute Force average / Hash Map average per dataset size
};

QString chartTitle(ChartKind kind);

// Time and speedup axes are logarithmic. Qt's log axis cannot print "1 us / 10 us / 1 ms" labels,
// so values are plotted as log10(value) on a category axis whose labels are the real units.
// `sizeIndex` selects the dataset size for TrialTimes (-1 = the largest). Caller owns the chart.
QChart* buildChart(ChartKind kind, const twosum::BenchmarkResult& result, const Palette& palette, int sizeIndex = -1);

QImage renderChartImage(ChartKind kind, const twosum::BenchmarkResult& result, const Palette& palette,
                        QSize size = QSize(1100, 620), int sizeIndex = -1);

}  // namespace gui
