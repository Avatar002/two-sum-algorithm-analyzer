#pragma once
// Application state shared by all pages: settings, latest results, benchmark thread.

#include <QObject>
#include <QThread>
#include <atomic>
#include <optional>

#include "BenchmarkWorker.h"
#include "Settings.h"
#include "benchmark/Benchmark.h"
#include "testing/TestSuite.h"

namespace gui {

class AppController : public QObject {
    Q_OBJECT
public:
    explicit AppController(QObject* parent = nullptr);
    ~AppController() override;

    const AppSettings& settings() const { return settings_; }
    void setSettings(const AppSettings& s);

    const std::optional<twosum::BenchmarkResult>& benchmark() const { return benchmark_; }
    const std::optional<twosum::TestSummary>& tests() const { return tests_; }
    bool isBenchmarkRunning() const { return running_; }

    // Config built from the saved defaults. On error returns false and sets *error.
    bool defaultConfig(twosum::BenchmarkConfig* out, QString* error) const;

    void runTests();
    // Starts a benchmark on a worker thread. Returns an error message, or an empty string on success.
    QString startBenchmark(const twosum::BenchmarkConfig& config);
    void cancelBenchmark();
    void setBenchmarkResult(const twosum::BenchmarkResult& r);  // used by headless mode and tests

    QString csvText() const;
    bool exportCsv(const QString& path, QString* error) const;
    QString defaultExportDir() const;
    void rememberExportDir(const QString& dir);

signals:
    void settingsChanged();
    void testsUpdated();
    void benchmarkStarted(const twosum::BenchmarkConfig& config);
    void benchmarkProgress(const twosum::BenchmarkProgress& p);
    void benchmarkSizeDone(const twosum::SizeBenchmark& s);
    void benchmarkFinished(bool cancelled);
    void benchmarkUpdated();  // a completed result replaced the previous one

private:
    void onWorkerFinished(const twosum::BenchmarkResult& r);

    AppSettings settings_;
    std::optional<twosum::BenchmarkResult> benchmark_;
    std::optional<twosum::TestSummary> tests_;
    QThread* thread_ = nullptr;
    std::atomic<bool> cancel_{false};
    bool running_ = false;
};

}  // namespace gui
