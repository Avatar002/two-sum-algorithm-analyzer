// GUI smoke tests: drive the real widgets (clicks, typing) on Qt's offscreen platform.

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <memory>

#include "AppController.h"
#include "BenchmarkPage.h"
#include "ChartPanel.h"
#include "MainWindow.h"
#include "ReportGenerator.h"
#include "ReportsPage.h"
#include "SettingsPage.h"
#include "SolverPage.h"
#include "TestCasesPage.h"
#include "Theme.h"
#include "benchmark/TimeFormat.h"

using namespace gui;

class GuiTests : public QObject {
    Q_OBJECT
    QTemporaryDir settingsDir_, outDir_;
    std::unique_ptr<AppController> controller_;
    std::unique_ptr<MainWindow> window_;

    template <class T> T* child(const QString& name) { return window_->findChild<T*>(name); }
    QString text(const QString& name) { auto* l = child<QLabel>(name); return l ? l->text() : QString("<missing:%1>").arg(name); }

private slots:
    void initTestCase() {
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsDir_.path());
        applyTheme(ThemeMode::Dark);
        controller_ = std::make_unique<AppController>();
        window_ = std::make_unique<MainWindow>(controller_.get());
        window_->show();
        QVERIFY(QTest::qWaitForWindowExposed(window_.get()));
    }

    void navigationButtonsOpenEveryPage() {
        const auto buttons = window_->findChildren<QPushButton*>("NavButton");
        QCOMPARE(buttons.size(), 7);
        for (QPushButton* b : buttons) {
            QTest::mouseClick(b, Qt::LeftButton);
            QCOMPARE(static_cast<int>(window_->currentPage()), b->property("pageIndex").toInt());
        }
    }

    void solverSpecExampleBothAlgorithms() {
        window_->navigateTo(PageId::Solver);
        auto* array = child<QPlainTextEdit>("arrayInput");
        auto* target = child<QLineEdit>("targetInput");
        QTest::keyClicks(array, "8, 3, 12, 7, 5");
        QTest::keyClicks(target, "15");
        QTest::mouseClick(child<QPushButton>("solveButton"), Qt::LeftButton);
        QCOMPARE(text("status_bruteforce"), QString("Solution Found"));
        QCOMPARE(text("status_hashmap"), QString("Solution Found"));
        QCOMPARE(text("firstValue_bruteforce"), QString("8"));
        QCOMPARE(text("secondValue_bruteforce"), QString("7"));
        QCOMPARE(text("firstIndex_bruteforce"), QString("0"));
        QCOMPARE(text("secondIndex_bruteforce"), QString("3"));
        // Hash Map: smallest second index -> 3 + 12 at indices 1, 2 (also a valid answer)
        QCOMPARE(text("firstIndex_hashmap").toInt() + 0, 1);
        QCOMPARE(text("secondIndex_hashmap"), QString("2"));
        QVERIFY(!text("time_bruteforce").isEmpty());
        QVERIFY(child<QLabel>("agreementLabel") != nullptr);
    }

    void solverValidation() {
        window_->navigateTo(PageId::Solver);
        auto* error = child<QLabel>("solverError");
        auto* array = child<QPlainTextEdit>("arrayInput");
        auto* target = child<QLineEdit>("targetInput");
        QTest::mouseClick(child<QPushButton>("clearButton"), Qt::LeftButton);

        QTest::mouseClick(child<QPushButton>("solveButton"), Qt::LeftButton);  // empty input
        QVERIFY(error->isVisible());

        array->setPlainText("1, abc, 3");
        target->setText("4");
        QTest::mouseClick(child<QPushButton>("solveButton"), Qt::LeftButton);
        QVERIFY(error->isVisible());
        QVERIFY(error->text().contains("abc"));
        QVERIFY(child<QLabel>("status_bruteforce") == nullptr);

        array->setPlainText("1, 2, 3");
        target->setText("4.5");
        QTest::mouseClick(child<QPushButton>("solveButton"), Qt::LeftButton);
        QVERIFY(error->isVisible() && error->text().contains("Target"));

        array->setPlainText("99999999999");
        target->setText("1");
        QTest::mouseClick(child<QPushButton>("solveButton"), Qt::LeftButton);
        QVERIFY(error->text().contains("32-bit"));
    }

    void solverNoSolutionAndSingleAlgorithm() {
        auto* solver = window_->solver();
        solver->setInput("[1 2 3 4]", "100");
        child<QRadioButton>("rbHash")->setChecked(true);
        solver->solve();
        QCOMPARE(text("status_hashmap"), QString("No Solution Found"));
        QVERIFY(child<QLabel>("status_bruteforce") == nullptr);
        child<QRadioButton>("rbBoth")->setChecked(true);
        // Arabic-Indic digits are accepted
        solver->setInput(QString::fromUtf8("\xD9\xA3\xD8\x8C \xD9\xA4\xD8\x8C \xD9\xA7"), QString::fromUtf8("\xD9\xA7"));
        solver->solve();
        QCOMPARE(text("status_bruteforce"), QString("Solution Found"));
        // overflow-safe: sum of two INT_MAX
        solver->setInput("2147483647, 2147483647", "4294967294");
        solver->solve();
        QCOMPARE(text("status_hashmap"), QString("Solution Found"));
        solver->setInput("2147483647, 1", "-2147483648");
        solver->solve();
        QCOMPARE(text("status_bruteforce"), QString("No Solution Found"));
    }

    void everyExampleRunsAndAgreesOnExistence() {
        auto* solver = window_->solver();
        for (int i = 0; i < solver->exampleCount(); ++i) {
            solver->loadExample(i);
            QCOMPARE(text("status_bruteforce"), text("status_hashmap"));
        }
    }

    void testsPageRunsAllTests() {
        window_->navigateTo(PageId::Tests);
        QVERIFY(!controller_->tests().has_value());
        QTest::mouseClick(child<QPushButton>("runTests"), Qt::LeftButton);
        QVERIFY(controller_->tests().has_value());
        QVERIFY(controller_->tests()->allPassed());
        QCOMPARE(text("statTotal").toInt(), static_cast<int>(controller_->tests()->total));
        QCOMPARE(text("statFailed"), QString("0"));
        QCOMPARE(text("statStatus"), QString("PASSED"));
        auto* table = child<QTableWidget>("testTable");
        QCOMPARE(table->rowCount(), static_cast<int>(controller_->tests()->total));
        QCOMPARE(table->item(0, 7)->text(), QString("PASS"));
        QCOMPARE(text("ovStatus"), QString("PASSED"));  // Overview mirrors the result
    }

    void benchmarkRunsOnWorkerThread() {
        window_->navigateTo(PageId::Benchmark);
        auto* sizes = child<QLineEdit>("sizesEdit");
        auto* reps = child<QSpinBox>("repsSpin");
        sizes->clear();
        QTest::keyClicks(sizes, "100, 500, 2000");
        reps->setValue(5);
        QSignalSpy finished(controller_.get(), &AppController::benchmarkFinished);
        QTest::mouseClick(child<QPushButton>("startBenchmark"), Qt::LeftButton);
        QVERIFY(controller_->isBenchmarkRunning());
        QVERIFY(!child<QPushButton>("startBenchmark")->isEnabled());  // controls locked while running
        QVERIFY(child<QPushButton>("cancelBenchmark")->isEnabled());
        QVERIFY(finished.wait(30000));
        QVERIFY(!controller_->isBenchmarkRunning());
        QVERIFY(child<QPushButton>("startBenchmark")->isEnabled());
        QVERIFY(controller_->benchmark().has_value());
        const auto& r = *controller_->benchmark();
        QCOMPARE(r.sizes.size(), std::size_t(3));
        QCOMPARE(r.config.repetitions, 5);
        for (const auto& s : r.sizes) {
            QCOMPARE(s.bruteForce.trialsNs.size(), std::size_t(5));
            QCOMPARE(s.hashMap.trialsNs.size(), std::size_t(5));
            QVERIFY(s.bruteForce.resultValid && s.hashMap.resultValid);
        }
        QCOMPARE(child<QTableWidget>("benchTable")->rowCount(), 6);
        QVERIFY(child<QTableWidget>("overviewTable")->rowCount() == 3);
    }

    void benchmarkRejectsBadInput() {
        window_->navigateTo(PageId::Benchmark);
        auto* sizes = child<QLineEdit>("sizesEdit");
        sizes->setText("abc");
        QTest::mouseClick(child<QPushButton>("startBenchmark"), Qt::LeftButton);
        QVERIFY(child<QLabel>("benchError")->isVisible());
        QVERIFY(!controller_->isBenchmarkRunning());
        sizes->setText("1");
        QTest::mouseClick(child<QPushButton>("startBenchmark"), Qt::LeftButton);
        QVERIFY(child<QLabel>("benchError")->isVisible());
        QVERIFY(!controller_->isBenchmarkRunning());
    }

    void benchmarkCanBeCancelled() {
        window_->navigateTo(PageId::Benchmark);
        const auto before = *controller_->benchmark();
        child<QLineEdit>("sizesEdit")->setText("100, 30000, 60000");
        QSignalSpy sizeDone(controller_.get(), &AppController::benchmarkSizeDone);
        QSignalSpy finished(controller_.get(), &AppController::benchmarkFinished);
        QTest::mouseClick(child<QPushButton>("startBenchmark"), Qt::LeftButton);
        QVERIFY(sizeDone.wait(15000));
        QTest::mouseClick(child<QPushButton>("cancelBenchmark"), Qt::LeftButton);
        QVERIFY(finished.wait(30000));
        QCOMPARE(finished.last().at(0).toBool(), true);
        QVERIFY(!controller_->isBenchmarkRunning());
        // the previous complete result is untouched
        QCOMPARE(controller_->benchmark()->sizes.size(), before.sizes.size());
        QCOMPARE(controller_->benchmark()->timestamp, before.timestamp);
        QVERIFY(child<QPushButton>("startBenchmark")->isEnabled());
    }

    void chartsUseRealResults() {
        window_->navigateTo(PageId::Reports);
        for (const char* name : {"chart1", "chart2", "chart3", "chart4"}) {
            auto* panel = child<ChartPanel>(name);
            QVERIFY(panel != nullptr);
            const QImage img = panel->grabImage(QSize(900, 500));
            QVERIFY(!img.isNull());
        }
        // chart images differ from a blank canvas of the same colour
        const QImage img = renderChartImage(ChartKind::SpeedupComparison, *controller_->benchmark(), currentPalette());
        QSet<QRgb> colours;
        for (int y = 0; y < img.height(); y += 7)
            for (int x = 0; x < img.width(); x += 7) colours.insert(img.pixel(x, y));
        QVERIFY(colours.size() > 5);
        // the chart must fill the image: a never-laid-out chart occupies only a tiny corner
        for (ChartKind k : {ChartKind::TrialTimes, ChartKind::TimeVsSize, ChartKind::AverageComparison, ChartKind::SpeedupComparison}) {
            const QImage c = renderChartImage(k, *controller_->benchmark(), currentPalette(), QSize(1000, 600));
            const QRgb bg = currentPalette().surface.rgb();
            int drawn = 0, total = 0;
            int minX = c.width(), maxX = 0, minY = c.height(), maxY = 0;
            for (int y = 0; y < c.height(); y += 3)
                for (int x = 0; x < c.width(); x += 3) {
                    ++total;
                    if (c.pixel(x, y) != bg) { ++drawn; minX = std::min(minX, x); maxX = std::max(maxX, x); minY = std::min(minY, y); maxY = std::max(maxY, y); }
                }
            QVERIFY2(drawn > total / 40, "chart covers too little of the image");
            QVERIFY2(maxX - minX > 800 && maxY - minY > 450, "chart does not span the image");
        }
    }

    void csvExportContainsMeasuredValues() {
        const QString path = outDir_.filePath("results.csv");
        QVERIFY(window_->reports()->exportCsvTo(path));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QStringList lines = QString::fromUtf8(f.readAll()).split("\r\n", Qt::SkipEmptyParts);
        QCOMPARE(lines.size(), 1 + 2 * 3);
        QVERIFY(lines[0].startsWith("Dataset Size,Algorithm,Trial 1,Trial 2,Trial 3,Trial 4,Trial 5,Average Time,Time Unit,Speedup"));
        const auto& first = controller_->benchmark()->sizes[0].bruteForce;
        QVERIFY(lines[1].contains(QString::fromStdString(twosum::formatNumber(first.trialsNs[0], 3))));
        QVERIFY(lines[2].contains("Hash Map"));
        // unwritable location -> failure and an error message, no crash
        QVERIFY(!window_->reports()->exportCsvTo("/nonexistent_dir_for_test/x.csv"));
        QVERIFY(child<QLabel>("reportMessage")->text().contains("Cannot open"));
    }

    void csvPreferencesAreApplied() {
        AppSettings s = controller_->settings();
        s.csvDelimiter = ';';
        s.csvUnit = twosum::TimeUnit::Microseconds;
        s.csvBom = true;
        controller_->setSettings(s);
        const QString path = outDir_.filePath("semi.csv");
        QVERIFY(window_->reports()->exportCsvTo(path));
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray data = f.readAll();
        QVERIFY(data.startsWith("\xEF\xBB\xBF" "Dataset Size;Algorithm;"));
        QVERIFY(data.contains("\xC2\xB5s"));
        s.csvDelimiter = ',';
        s.csvUnit = twosum::TimeUnit::Nanoseconds;
        s.csvBom = false;
        controller_->setSettings(s);
    }

    void reportContainsRealData() {
        const QString dir = outDir_.filePath("report");
        QVERIFY(window_->reports()->generateReportInto(dir));
        QVERIFY(QFile::exists(dir + "/Technical_Report.md"));
        QVERIFY(QFile::exists(dir + "/Technical_Report.pdf"));
        QVERIFY(QFile::exists(dir + "/summary.json"));
        QVERIFY(QFile::exists(dir + "/charts/chart4_speedup.png"));
        QFile md(dir + "/Technical_Report.md");
        QVERIFY(md.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(md.readAll());
        const auto& s0 = controller_->benchmark()->sizes[0];
        QVERIFY(text.contains(QString::fromStdString(twosum::formatDuration(s0.bruteForce.stats.average))));
        for (int i = 1; i <= 23; ++i) QVERIFY2(text.contains(QString("## %1. ").arg(i)), qPrintable(QString("missing section %1").arg(i)));
        QVERIFY(!text.contains("{{"));  // no unreplaced template tokens
        // the PDF must really contain the 2 flowcharts + 4 charts (1100 px wide); a missing image becomes a 16 px icon
        QFile pdf(dir + "/Technical_Report.pdf");
        QVERIFY(pdf.open(QIODevice::ReadOnly));
        const QByteArray bytes = pdf.readAll();
        QVERIFY(bytes.startsWith("%PDF"));
        QVERIFY2(bytes.count("/Width 1100") >= 6, "report images are missing from the PDF");
    }

    void reportTemplateWithoutMeasurements() {
        const QString dir = outDir_.filePath("template");
        ReportFiles files;
        QString error;
        QVERIFY(generateReport(dir, nullptr, nullptr, &files, &error));
        QFile md(files.markdown);
        QVERIFY(md.open(QIODevice::ReadOnly));
        const QString text = QString::fromUtf8(md.readAll());
        QVERIFY(text.contains("No benchmark has been executed yet"));
        QVERIFY(!text.contains("{{"));
    }

    void settingsPersistAndThemeSwitches() {
        window_->navigateTo(PageId::Settings);
        AppSettings s = controller_->settings();
        s.theme = ThemeMode::Light;
        s.repetitions = 7;
        s.sizes = "200, 400";
        controller_->setSettings(s);
        QCOMPARE(currentPalette().mode, ThemeMode::Light);
        QCOMPARE(AppSettings::load().repetitions, 7);
        QCOMPARE(AppSettings::load().sizes, QString("200, 400"));
        window_->navigateTo(PageId::Benchmark);
        QCOMPARE(child<QSpinBox>("repsSpin")->value(), 7);  // Benchmark Lab picks the new default up
        QCOMPARE(child<QLineEdit>("sizesEdit")->text(), QString("200, 400"));
        s.theme = ThemeMode::Dark;
        s.repetitions = 5;
        s.sizes = "100, 1000, 10000";
        controller_->setSettings(s);
        QCOMPARE(currentPalette().mode, ThemeMode::Dark);
        QCOMPARE(child<QSpinBox>("repsSpin")->value(), 5);
    }

    void cleanupTestCase() {
        window_.reset();
        controller_.reset();
    }
};

QTEST_MAIN(GuiTests)
#include "test_gui.moc"
