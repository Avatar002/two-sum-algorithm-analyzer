#include "AppController.h"

#include <QDir>
#include <QSaveFile>
#include <QStandardPaths>

#include "data/InputParser.h"
#include "exporters/CsvExporter.h"

namespace gui {

AppController::AppController(QObject* parent) : QObject(parent), settings_(AppSettings::load()) {
    qRegisterMetaType<twosum::BenchmarkConfig>("twosum::BenchmarkConfig");
    qRegisterMetaType<twosum::BenchmarkProgress>("twosum::BenchmarkProgress");
    qRegisterMetaType<twosum::SizeBenchmark>("twosum::SizeBenchmark");
    qRegisterMetaType<twosum::BenchmarkResult>("twosum::BenchmarkResult");
}

AppController::~AppController() {
    if (thread_) {
        cancel_ = true;
        thread_->quit();
        thread_->wait();
    }
}

void AppController::setSettings(const AppSettings& s) {
    settings_ = s;
    settings_.save();
    emit settingsChanged();
}

bool AppController::defaultConfig(twosum::BenchmarkConfig* out, QString* error) const {
    const auto sizes = twosum::parseSizeList(settings_.sizes.toStdString());
    if (!sizes.ok) {
        if (error) *error = QString::fromStdString(sizes.error);
        return false;
    }
    twosum::BenchmarkConfig c;
    c.sizes = sizes.sizes;
    c.repetitions = settings_.repetitions;
    c.seed = settings_.seed;
    c.placement = settings_.placement;
    c.warmup = settings_.warmup;
    *out = c;
    return true;
}

void AppController::runTests() {
    tests_ = twosum::runTestSuite(static_cast<std::size_t>(settings_.randomTests), settings_.testSeed);
    emit testsUpdated();
}

QString AppController::startBenchmark(const twosum::BenchmarkConfig& config) {
    if (running_) return "A benchmark is already running.";
    const std::string err = twosum::validateConfig(config);
    if (!err.empty()) return QString::fromStdString(err);

    cancel_ = false;
    running_ = true;
    thread_ = new QThread(this);
    auto* worker = new BenchmarkWorker;
    worker->moveToThread(thread_);
    connect(thread_, &QThread::started, worker, [worker, config, this] { worker->run(config, &cancel_); });
    connect(thread_, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &BenchmarkWorker::progress, this, &AppController::benchmarkProgress);
    connect(worker, &BenchmarkWorker::sizeDone, this, &AppController::benchmarkSizeDone);
    connect(worker, &BenchmarkWorker::finished, this, &AppController::onWorkerFinished);
    emit benchmarkStarted(config);
    thread_->start();
    return {};
}

void AppController::cancelBenchmark() { cancel_ = true; }

void AppController::onWorkerFinished(const twosum::BenchmarkResult& r) {
    // Stop the thread before publishing the result so that no worker code can still be running.
    thread_->quit();
    thread_->wait();
    thread_->deleteLater();
    thread_ = nullptr;
    running_ = false;
    if (!r.cancelled) {  // cancelled runs are incomplete experiments and are not kept as results
        benchmark_ = r;
        emit benchmarkUpdated();
    }
    emit benchmarkFinished(r.cancelled);
}

void AppController::setBenchmarkResult(const twosum::BenchmarkResult& r) {
    benchmark_ = r;
    emit benchmarkUpdated();
}

QString AppController::csvText() const {
    if (!benchmark_) return {};
    return QString::fromStdString(twosum::benchmarkToCsv(*benchmark_, settings_.csvOptions()));
}

bool AppController::exportCsv(const QString& path, QString* error) const {
    if (!benchmark_ || benchmark_->sizes.empty()) {
        if (error) *error = "There are no benchmark results to export. Run a benchmark first.";
        return false;
    }
    const std::string text = twosum::benchmarkToCsv(*benchmark_, settings_.csvOptions());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (error) *error = "Cannot open the file for writing: " + f.errorString();
        return false;
    }
    if (f.write(text.data(), static_cast<qint64>(text.size())) != static_cast<qint64>(text.size())) {
        if (error) *error = "Writing failed: " + f.errorString();
        return false;
    }
    if (!f.commit()) {
        if (error) *error = "Could not finish writing the file: " + f.errorString();
        return false;
    }
    return true;
}

QString AppController::defaultExportDir() const {
    if (!settings_.lastExportDir.isEmpty() && QDir(settings_.lastExportDir).exists()) return settings_.lastExportDir;
    const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return docs.isEmpty() ? QDir::homePath() : docs;
}

void AppController::rememberExportDir(const QString& dir) {
    settings_.lastExportDir = dir;
    settings_.save();
}

}  // namespace gui
