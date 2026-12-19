#pragma once
// Table of benchmark measurements (every trial, average, speedup).

#include <QTableWidget>

#include "benchmark/Benchmark.h"

namespace gui {

class BenchmarkTable : public QTableWidget {
    Q_OBJECT
public:
    enum class Mode { Full, Summary };
    explicit BenchmarkTable(Mode mode = Mode::Full, QWidget* parent = nullptr);

    void reset(int repetitions);                       // empty table with the right columns
    void setResult(const twosum::BenchmarkResult& r);  // replaces all rows
    void appendSize(const twosum::SizeBenchmark& s);   // adds the rows of one dataset size
    bool hasUnreliableTimings() const { return unreliable_; }

private:
    void configureColumns();
    Mode mode_;
    int reps_ = 5;
    bool unreliable_ = false;
};

}  // namespace gui
