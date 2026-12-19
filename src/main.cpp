// Two Sum Algorithm Analyzer: application entry point.
//
// Normal start: opens the desktop application.
// Headless helpers (used to produce the delivered report, CSV and screenshots):
//   --auto-report <dir>   run tests + benchmark, write report (md/pdf), charts, summary.json, CSV into <dir>
//   --screenshots <dir>   run tests + benchmark and save one PNG per page into <dir>
//   --sizes "100,1000,10000"  --reps 5  --csv <file>  --light

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QSettings>
#include <atomic>
#include <cstdio>

#include "AppController.h"
#include "MainWindow.h"
#include "BenchmarkPage.h"
#include "SolverPage.h"
#include "ReportGenerator.h"
#include "Theme.h"
#include "data/InputParser.h"

namespace {

void pump() {
    for (int i = 0; i < 4; ++i) QApplication::processEvents();
}

int runHeadless(gui::AppController& controller, gui::MainWindow& window, const QCommandLineParser& cli) {
    twosum::BenchmarkConfig cfg;
    QString err;
    if (!controller.defaultConfig(&cfg, &err)) { std::fprintf(stderr, "Invalid settings: %s\n", qPrintable(err)); return 2; }
    if (cli.isSet("sizes")) {
        const auto parsed = twosum::parseSizeList(cli.value("sizes").toStdString());
        if (!parsed.ok) { std::fprintf(stderr, "Invalid --sizes: %s\n", parsed.error.c_str()); return 2; }
        cfg.sizes = parsed.sizes;
    }
    if (cli.isSet("reps")) cfg.repetitions = cli.value("reps").toInt();
    if (const std::string e = twosum::validateConfig(cfg); !e.empty()) { std::fprintf(stderr, "Invalid benchmark options: %s\n", e.c_str()); return 2; }

    std::printf("Running correctness tests...\n");
    controller.runTests();
    const auto& t = *controller.tests();
    std::printf("  %zu tests, %zu passed, %zu failed -> %s\n", t.total, t.passed, t.failed, t.overallStatus().c_str());

    std::printf("Running benchmark (%d trials per algorithm)...\n", cfg.repetitions);
    twosum::BenchmarkCallbacks cb;
    cb.onSizeDone = [](const twosum::SizeBenchmark& s) {
        std::printf("  n = %zu: Brute Force %s, Hash Map %s, speedup %.2fx\n", s.size, twosum::formatDuration(s.bruteForce.stats.average).c_str(),
                    twosum::formatDuration(s.hashMap.stats.average).c_str(), s.speedup);
        std::fflush(stdout);
    };
    std::atomic<bool> never{false};
    controller.setBenchmarkResult(twosum::runBenchmark(cfg, cb, never));
    pump();

    const QString reportDir = cli.value("auto-report");
    if (cli.isSet("csv") || !reportDir.isEmpty()) {
        const QString csv = cli.isSet("csv") ? cli.value("csv") : QDir(reportDir).filePath("benchmark_results.csv");
        QDir().mkpath(QFileInfo(csv).absolutePath());
        QString e;
        if (!controller.exportCsv(csv, &e)) { std::fprintf(stderr, "CSV export failed: %s\n", qPrintable(e)); return 1; }
        std::printf("CSV written: %s\n", qPrintable(csv));
    }

    if (cli.isSet("screenshots")) {
        const QString dir = cli.value("screenshots");
        QDir().mkpath(dir);
        window.show();
        struct Shot { gui::PageId id; const char* name; int height; };
        const Shot shots[] = {
            {gui::PageId::Overview, "01_overview", 1480},   {gui::PageId::Solver, "02_solver", 900},
            {gui::PageId::Comparison, "03_comparison", 3300}, {gui::PageId::Benchmark, "04_benchmark_lab", 900},
            {gui::PageId::Tests, "05_test_cases", 900},     {gui::PageId::Reports, "06_reports", 1900},
            {gui::PageId::Settings, "07_settings", 1000},
        };
        window.solver()->loadExample(0);
        for (const Shot& s : shots) {
            window.resize(1360, s.height);
            window.navigateTo(s.id);
            pump();
            const QString path = QDir(dir).filePath(QString(s.name) + ".png");
            if (!window.grab().save(path)) { std::fprintf(stderr, "Cannot save %s\n", qPrintable(path)); return 1; }
            std::printf("Screenshot: %s\n", qPrintable(path));
        }
    }

    if (!reportDir.isEmpty()) {
        gui::ReportFiles files;
        QString e;
        const auto& b = controller.benchmark();
        if (!gui::generateReport(reportDir, &*b, &t, &files, &e)) { std::fprintf(stderr, "Report failed: %s\n", qPrintable(e)); return 1; }
        std::printf("Report: %s\n        %s\n", qPrintable(files.markdown), qPrintable(files.pdf));
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Two Sum Algorithm Analyzer");
    QApplication::setOrganizationName("TwoSumAnalyzer");
    QApplication::setApplicationVersion("1.0.0");

    QCommandLineParser cli;
    cli.setApplicationDescription("Two Sum Algorithm Analyzer");
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addOption({"auto-report", "Headless: run tests and benchmark and write the report into <dir>.", "dir"});
    cli.addOption({"screenshots", "Headless: save a screenshot of every page into <dir>.", "dir"});
    cli.addOption({"csv", "Headless: write the benchmark CSV to <file>.", "file"});
    cli.addOption({"sizes", "Headless: dataset sizes, e.g. \"100,1000,10000\".", "list"});
    cli.addOption({"reps", "Headless: trials per algorithm (default from settings, 5).", "n"});
    cli.addOption({"light", "Use the light theme (headless modes).", ""});
    cli.process(app);

    const bool headless = cli.isSet("auto-report") || cli.isSet("screenshots") || cli.isSet("csv");
    if (headless) {  // never touch the user's real settings in headless mode
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, QDir::tempPath() + "/twosum_headless_settings");
        QSettings("TwoSumAnalyzer", "TwoSumAlgorithmAnalyzer").clear();
    }

    gui::AppController controller;
    if (headless) {
        gui::AppSettings s;  // defaults: 5 trials, 100/1000/10000
        s.theme = cli.isSet("light") ? gui::ThemeMode::Light : gui::ThemeMode::Dark;
        controller.setSettings(s);
    }
    gui::applyTheme(controller.settings().theme);

    gui::MainWindow window(&controller);
    if (headless) return runHeadless(controller, window, cli);
    window.show();
    return app.exec();
}
