#pragma once
// Runs the benchmark on a worker thread. It never touches widgets: results travel by signals.

#include <QMetaType>
#include <QObject>
#include <atomic>

#include "benchmark/Benchmark.h"

Q_DECLARE_METATYPE(twosum::BenchmarkConfig)
Q_DECLARE_METATYPE(twosum::BenchmarkProgress)
Q_DECLARE_METATYPE(twosum::SizeBenchmark)
Q_DECLARE_METATYPE(twosum::BenchmarkResult)

namespace gui {

class BenchmarkWorker : public QObject {
    Q_OBJECT
public slots:
    void run(twosum::BenchmarkConfig config, std::atomic<bool>* cancel);

signals:
    void progress(twosum::BenchmarkProgress p);
    void sizeDone(twosum::SizeBenchmark s);
    void finished(twosum::BenchmarkResult result);
};

}  // namespace gui
