#include "ReportGenerator.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QRegularExpression>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPageSize>
#include <QPdfWriter>
#include <QSysInfo>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFragment>
#include <QTextTable>

#include "ChartFactory.h"
#include "FlowchartWidget.h"
#include "Theme.h"
#include "UiHelpers.h"
#include "benchmark/TimeFormat.h"

namespace gui {
namespace {

QString dur(double ns) { return QString::fromStdString(twosum::formatDuration(ns)); }
QString n(std::size_t v) { return ui::formatInt(static_cast<long long>(v)); }
QString fx(double v) { return QString::number(v, 'f', v >= 100 ? 0 : 2); }

QString readTemplate() {
    QFile f(":/report/report_template.md");
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

QString environmentText() {
    return QString("%1, %2; Qt %3; C++ build %4; %5")
        .arg(QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(), qVersion(),
             QString::fromStdString(twosum::buildTypeDescription()), QString::fromStdString(twosum::compilerDescription()));
}

QString testSection(const twosum::TestSummary* t) {
    if (!t) return "The correctness tests have not been run yet. Run them on the *Test Cases* page and generate the report again.";
    QString s;
    s += QString("The suite contains %1 tests (%2 predefined edge cases and %3 seeded random cases).\n\n")
             .arg(t->total).arg(twosum::predefinedTestCases().size()).arg(t->total - twosum::predefinedTestCases().size());
    s += "| Total tests | Passed | Failed | Pass percentage | Overall status |\n|---:|---:|---:|---:|:---|\n";
    s += QString("| %1 | %2 | %3 | %4 % | **%5** |\n\n").arg(t->total).arg(t->passed).arg(t->failed)
             .arg(t->passPercent, 0, 'f', 1).arg(QString::fromStdString(t->overallStatus()));
    s += "Predefined edge cases (both algorithms must return a valid pair when one exists):\n\n";
    s += "| # | Test | Array | Target | Exp. | Brute Force | Hash Map | Result |\n|---:|:---|:---|---:|:---|:---|:---|:---:|\n";
    int i = 0;
    auto res = [](const twosum::TwoSumResult& r) {
        return r.found ? QString("(%1, %2)").arg(r.firstIndex).arg(r.secondIndex) : QString("none");
    };
    for (const auto& o : t->outcomes) {
        if (o.test.category != "Predefined") continue;
        s += QString("| %1 | %2 | `%3` | %4 | %5 | %6 | %7 | %8 |\n").arg(++i).arg(QString::fromStdString(o.test.name))
                 .arg(QString::fromStdString(twosum::describeArray(o.test.values, 4)).replace('|', '/'))
                 .arg(ui::formatInt(o.test.target)).arg(o.test.expectedFound ? "exists" : "none").arg(res(o.bruteForce))
                 .arg(res(o.hashMap)).arg(o.passed ? "PASS" : "**FAIL**");
    }
    return s;
}

QString benchConfig(const twosum::BenchmarkResult* b) {
    if (!b) return "No benchmark has been executed yet. Run a benchmark in the *Benchmark Lab* and generate the report again; "
                   "this section and sections 17 to 19 are then filled with the measured data.";
    QStringList sizes;
    for (auto s : b->config.sizes) sizes << n(s);
    QString s = "| Setting | Value |\n|:---|:---|\n";
    s += "| Run started | " + QString::fromStdString(b->timestamp) + " |\n";
    s += "| Dataset sizes | " + sizes.join(", ") + " |\n";
    s += QString("| Trials per algorithm and size | %1 |\n").arg(b->config.repetitions);
    s += QString("| Random seed | %1 |\n").arg(b->config.seed);
    s += "| Solution position | " + QString::fromStdString(twosum::placementName(b->config.placement)) + " |\n";
    s += QString("| Warm-up run | %1 |\n").arg(b->config.warmup ? "yes (unrecorded)" : "no");
    s += "| Build type | " + QString::fromStdString(b->buildType) + " |\n";
    s += "| Compiler | " + QString::fromStdString(b->compiler) + " |\n";
    s += QString("| Estimated timer resolution | %1 |\n").arg(dur(b->timerResolutionNs));
    s += QString("| Total run time | %1 s |\n").arg(b->totalSeconds, 0, 'f', 2);
    s += QString("| All returned pairs verified valid | %1 |\n").arg(b->allResultsValid() ? "yes" : "**NO**");
    return s;
}

QString avgTable(const twosum::BenchmarkResult* b) {
    if (!b) return "*No benchmark data yet.*";
    QString s = "**Average and median execution time per dataset size**\n\n| Dataset size | Brute Force (average) | Brute Force (median) | Hash Map (average) | Hash Map (median) | Speedup (averages) |\n|---:|---:|---:|---:|---:|---:|\n";
    for (const auto& r : b->sizes)
        s += QString("| %1 | %2%3 | %4 | %5%6 | %7 | %8x |\n").arg(n(r.size), dur(r.bruteForce.stats.average), r.bruteForce.belowTimerReliability ? " \u2020" : "",
                                                            dur(r.bruteForce.stats.median), dur(r.hashMap.stats.average), r.hashMap.belowTimerReliability ? " \u2020" : "")
                 .arg(dur(r.hashMap.stats.median), fx(r.speedup));
    s += "\nSpeedup = Brute Force average / Hash Map average (the quantity required by the experiment). The median is shown because it is less sensitive to a single disturbed trial. "
         "A dagger marks values that include trials shorter than ten times the timer resolution.\n";
    return s;
}

QString trialTable(const twosum::BenchmarkResult* b) {
    if (!b) return {};
    QString header = "| Dataset size | Algorithm |";
    QString sep = "|---:|:---|";
    for (int t = 1; t <= b->config.repetitions; ++t) { header += QString(" Trial %1 |").arg(t); sep += "---:|"; }
    header += " Average | Min | Max | Std dev |\n";
    sep += "---:|---:|---:|---:|\n";
    QString s = "**Every recorded measurement**\n\n" + header + sep;
    for (const auto& r : b->sizes) {
        for (const twosum::AlgorithmTiming* t : {&r.bruteForce, &r.hashMap}) {
            s += QString("| %1 | %2 |").arg(n(r.size), QString::fromStdString(twosum::algorithmName(t->algorithm)));
            for (double v : t->trialsNs) s += " " + dur(v) + " |";
            s += QString(" %1 | %2 | %3 | %4 |\n").arg(dur(t->stats.average), dur(t->stats.min), dur(t->stats.max), dur(t->stats.stddev));
        }
    }
    return s;
}

QString analysis(const twosum::BenchmarkResult* b) {
    if (!b || b->sizes.empty()) return "*No benchmark data yet, so no analysis can be given.*";
    QString s = "**Measured speedup**\n\n";
    for (const auto& r : b->sizes) {
        s += QString("* n = %1: Brute Force averaged %2, Hash Map averaged %3, a speedup of %4x%5.\n").arg(n(r.size), dur(r.bruteForce.stats.average),
                 dur(r.hashMap.stats.average), fx(r.speedup), r.speedup < 1.0 ? " (Hash Map was slower here)" : "");
    }
    QString outliers;
    for (const auto& r : b->sizes)
        for (const twosum::AlgorithmTiming* t : {&r.bruteForce, &r.hashMap})
            for (std::size_t k = 0; k < t->trialsNs.size(); ++k)
                if (t->stats.median > 0 && t->trialsNs[k] > 3.0 * t->stats.median)
                    outliers += QString("* n = %1, %2, trial %3 took %4, %5x its median (%6). Such a trial is most likely a disturbance (scheduling, cache, frequency) rather than the algorithm; it raises the average but not the median.\n")
                                    .arg(n(r.size), QString::fromStdString(twosum::algorithmName(t->algorithm))).arg(k + 1).arg(dur(t->trialsNs[k]), fx(t->trialsNs[k] / t->stats.median), dur(t->stats.median));
    if (!outliers.isEmpty()) s += "\n**Trials that deviate strongly from the median**\n\n" + outliers;
    bool wrote = false;
    for (std::size_t i = 1; i < b->sizes.size(); ++i) {
        const auto& a = b->sizes[i - 1];
        const auto& c = b->sizes[i];
        const double k = static_cast<double>(c.size) / static_cast<double>(a.size);
        if (k < 1.5 || a.bruteForce.stats.average <= 0 || a.hashMap.stats.average <= 0) continue;
        if (!wrote) { s += "\n**Measured growth compared with the theoretical prediction**\n\n| From n to n | Size factor k | Brute Force growth (measured) | Predicted k^2 | Hash Map growth (measured) | Predicted k |\n|:---|---:|---:|---:|---:|---:|\n"; wrote = true; }
        s += QString("| %1 to %2 | %3 | %4x | %5x | %6x | %7x |\n").arg(n(a.size), n(c.size), fx(k),
                 fx(c.bruteForce.stats.average / a.bruteForce.stats.average), fx(k * k),
                 fx(c.hashMap.stats.average / a.hashMap.stats.average), fx(k));
    }
    if (wrote)
        s += "\nA measured growth close to the prediction supports the theoretical complexity. Differences are expected: possible causes are CPU cache effects "
             "(larger arrays no longer fit in fast caches), memory allocation inside `std::unordered_map`, timer resolution at the smallest sizes and background activity on the machine.\n";
    bool slower = false;
    for (const auto& r : b->sizes) slower = slower || r.speedup < 1.0;
    if (slower)
        s += "\nAt least one dataset size shows a speedup below 1: for such small inputs the fixed costs of hashing and node allocation were larger than the cost of the few pair comparisons.\n";
    return s;
}

QString limitationsDynamic(const twosum::BenchmarkResult* b) {
    if (!b) return {};
    QString s;
    if (b->buildType.rfind("Release", 0) != 0) s += "* **This benchmark was run with a Debug (non-optimised) build; the timings are not representative.**\n";
    bool unrel = false;
    for (const auto& r : b->sizes) unrel = unrel || r.bruteForce.belowTimerReliability || r.hashMap.belowTimerReliability;
    if (unrel) s += QString("* In this run some trials were shorter than ten times the estimated timer resolution (%1), so those values have limited precision (marked \u2020).\n").arg(dur(b->timerResolutionNs));
    if (b->config.placement != twosum::SolutionPlacement::End)
        s += "* The planted solution was not at the end of the array, so Brute Force was not measured in its worst case.\n";
    return s;
}

QString conclusion(const twosum::BenchmarkResult* b, const twosum::TestSummary* t) {
    QString s = "Both algorithms were implemented from scratch in C++17 and handle duplicates, negative numbers, zero, empty and single-element arrays and the 32-bit extremes using 64-bit arithmetic. ";
    if (t) s += QString("The built-in test suite ran %1 tests with the overall status %2. ").arg(t->total).arg(QString::fromStdString(t->overallStatus()));
    else s += "The built-in test suite had not been run when this report was generated. ";
    if (!b || b->sizes.empty()) return s + "No benchmark had been executed, so no performance conclusion is drawn yet.";
    const auto& last = b->sizes.back();
    s += QString("In the benchmark, the Hash Map solution was %1x %2 than Brute Force for n = %3 (%4 versus %5 on average over %6 trials). ")
             .arg(fx(last.speedup >= 1 ? last.speedup : 1.0 / last.speedup), last.speedup >= 1 ? "faster" : "slower", n(last.size),
                  dur(last.hashMap.stats.average), dur(last.bruteForce.stats.average)).arg(b->config.repetitions);
    s += "The measured growth between dataset sizes is listed in section 19 next to the growth predicted by `O(n^2)` and `O(n)`; the experiment illustrates that asymptotic complexity describes scaling, "
         "while the absolute times and the crossover point depend on constant factors and on the machine.";
    return s;
}

// --- PDF ------------------------------------------------------------------
void styleDocument(QTextDocument& doc) {
    // tables: borders, padding, shaded header row
    for (QTextFrame* frame : doc.rootFrame()->childFrames()) {
        auto* table = qobject_cast<QTextTable*>(frame);
        if (!table) continue;
        QTextTableFormat tf = table->format();
        tf.setBorder(0.8);
        tf.setBorderStyle(QTextFrameFormat::BorderStyle_Solid);
        tf.setBorderBrush(QColor("#9aa3af"));
        tf.setBorderCollapse(false);
        tf.setCellPadding(4);
        tf.setCellSpacing(0);
        tf.setWidth(QTextLength(QTextLength::PercentageLength, 100));
        table->setFormat(tf);
        for (int col = 0; col < table->columns(); ++col) {
            QTextTableCell cell = table->cellAt(0, col);
            QTextCharFormat cf = cell.format();
            cf.setBackground(QColor("#e8ebf0"));
            cell.setFormat(cf);
        }
    }
}

bool writePdf(const QString& markdown, const QString& path, const QMap<QString, QImage>& images) {
    QTextDocument doc;
    QFont body = uiFont(13);
    doc.setDefaultFont(body);
    doc.setDefaultStyleSheet("body { color: #1b2027; } code, pre { font-family: Consolas, 'DejaVu Sans Mono', monospace; }"
                             "h1 { font-size: 24px; } h2 { font-size: 17px; margin-top: 14px; } th { background-color: #e8ebf0; }");
    doc.setDocumentMargin(52);  // about 14 mm at 96 dpi, applied inside the page
    // Markdown images are replaced by tokens first: the importer's own image fragments are not reliable for printing.
    QStringList names;
    QString mdText = markdown;
    static const QRegularExpression imageRe(R"(!\[[^\]]*\]\(([^)]+)\))");
    for (QRegularExpressionMatch m = imageRe.match(mdText); m.hasMatch(); m = imageRe.match(mdText)) {
        mdText.replace(m.capturedStart(), m.capturedLength(), QString("@@IMG%1@@").arg(names.size()));
        names << m.captured(1);
    }
    doc.setMarkdown(mdText);
    // setMarkdown() clears all resources, so the images must be registered after it
    for (auto it = images.begin(); it != images.end(); ++it) doc.addResource(QTextDocument::ImageResource, QUrl(it.key()), it.value());
    styleDocument(doc);
    // swap the image tokens for explicitly built images (name + printable size)
    for (int k = 0; k < names.size(); ++k) {
        const QImage img = images.value(names[k]);
        QTextCursor c = doc.find(QString("@@IMG%1@@").arg(k));
        if (c.isNull() || img.isNull()) continue;
        const qreal w = std::min<qreal>(img.width(), names[k].startsWith("charts/flowchart") ? 400 : 600);
        QTextImageFormat fmt;
        fmt.setName(names[k]);
        fmt.setWidth(w);
        fmt.setHeight(w * img.height() / img.width());
        c.insertImage(fmt);
    }

    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(0, 0, 0, 0), QPageLayout::Millimeter);
    writer.setResolution(96);
    writer.setTitle("Two Sum Algorithm Analyzer - Technical Report");
    writer.setCreator("Two Sum Algorithm Analyzer");
    doc.print(&writer);
    return QFileInfo(path).exists() && QFileInfo(path).size() > 0;
}

QJsonObject statsJson(const twosum::AlgorithmTiming& t) {
    QJsonArray trials;
    for (double v : t.trialsNs) trials.append(v);
    return {{"trialsNs", trials}, {"averageNs", t.stats.average}, {"minNs", t.stats.min}, {"maxNs", t.stats.max},
            {"stddevNs", t.stats.stddev}, {"medianNs", t.stats.median}, {"resultValid", t.resultValid}};
}

}  // namespace

QString buildReportMarkdown(const twosum::BenchmarkResult* b, const twosum::TestSummary* t, const QString& flowBf, const QString& flowHm,
                            const QStringList& chartFiles) {
    QString md = readTemplate();
    QString charts;
    if (!b || b->sizes.empty() || chartFiles.size() < 4) {
        charts = "*No benchmark has been executed yet, so there are no charts.*";
    } else {
        const char* captions[] = {"Brute Force vs Hash Map: every trial of the largest dataset size", "Average execution time versus dataset size (log-log)",
                                  "Average execution time per dataset size", "Speedup (Brute Force average / Hash Map average)"};
        for (int i = 0; i < 4; ++i) charts += QString("**Chart %1.** %2\n\n![%2](%3)\n\n").arg(i + 1).arg(captions[i], chartFiles[i]);
        charts += "Time axes are logarithmic (each gridline is ten times the previous one); the axis labels show the real time units.\n";
    }
    const QMap<QString, QString> tokens = {
        {"APP_VERSION", "1.0.0"},
        {"DATE", QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm")},
        {"ENVIRONMENT", environmentText()},
        {"FLOW_BF", flowBf},
        {"FLOW_HM", flowHm},
        {"TEST_SECTION", testSection(t)},
        {"BENCH_CONFIG", benchConfig(b)},
        {"RESULTS_AVG_TABLE", avgTable(b)},
        {"RESULTS_TRIAL_TABLE", trialTable(b)},
        {"CHARTS", charts},
        {"PERF_ANALYSIS", analysis(b)},
        {"LIMITATIONS_DYNAMIC", limitationsDynamic(b)},
        {"CONCLUSION", conclusion(b, t)},
    };
    for (auto it = tokens.begin(); it != tokens.end(); ++it) md.replace("{{" + it.key() + "}}", it.value());
    return md;
}

bool generateReport(const QString& directory, const twosum::BenchmarkResult* bench, const twosum::TestSummary* tests, ReportFiles* files,
                    QString* error) {
    QDir dir(directory);
    if (!dir.mkpath(".") || !dir.mkpath("charts")) {
        if (error) *error = "Cannot create the output folder: " + directory;
        return false;
    }
    const Palette light = paletteFor(ThemeMode::Light);
    QMap<QString, QImage> images;
    ReportFiles out;
    out.directory = dir.absolutePath();

    auto saveImage = [&](const QString& rel, const QImage& img) -> bool {
        if (!img.save(dir.filePath(rel))) return false;
        images.insert(rel, img.convertToFormat(QImage::Format_RGB32));  // opaque: smaller and safe for the PDF engine
        out.images << dir.filePath(rel);
        return true;
    };

    const QString flowBf = "charts/flowchart_brute_force.png", flowHm = "charts/flowchart_hash_map.png";
    if (!saveImage(flowBf, renderFlowchart(bruteForceFlowchart(light), light, 1100)) ||
        !saveImage(flowHm, renderFlowchart(hashMapFlowchart(light), light, 1100))) {
        if (error) *error = "Cannot write the flowchart images.";
        return false;
    }
    QStringList chartFiles;
    if (bench && !bench->sizes.empty()) {
        const ChartKind kinds[] = {ChartKind::TrialTimes, ChartKind::TimeVsSize, ChartKind::AverageComparison, ChartKind::SpeedupComparison};
        const char* names[] = {"chart1_trial_times.png", "chart2_time_vs_size.png", "chart3_average_comparison.png", "chart4_speedup.png"};
        for (int i = 0; i < 4; ++i) {
            const QString rel = QString("charts/") + names[i];
            if (!saveImage(rel, renderChartImage(kinds[i], *bench, light, QSize(1100, 620), -1))) {
                if (error) *error = "Cannot write chart image " + rel;
                return false;
            }
            chartFiles << rel;
        }
    }

    const QString md = buildReportMarkdown(bench, tests, flowBf, flowHm, chartFiles);
    QFile mdFile(dir.filePath("Technical_Report.md"));
    if (!mdFile.open(QIODevice::WriteOnly | QIODevice::Truncate) || mdFile.write(md.toUtf8()) < 0) {
        if (error) *error = "Cannot write Technical_Report.md: " + mdFile.errorString();
        return false;
    }
    mdFile.close();
    out.markdown = mdFile.fileName();

    out.pdf = dir.filePath("Technical_Report.pdf");
    if (!writePdf(md, out.pdf, images)) {
        if (error) *error = "The Markdown report was written, but the PDF could not be created.";
        out.pdf.clear();
        if (files) *files = out;
        return false;
    }

    // machine-readable summary (used for the presentation)
    QJsonObject root;
    root["generated"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    if (tests)
        root["tests"] = QJsonObject{{"total", static_cast<int>(tests->total)}, {"passed", static_cast<int>(tests->passed)},
                                    {"failed", static_cast<int>(tests->failed)}, {"passPercent", tests->passPercent},
                                    {"status", QString::fromStdString(tests->overallStatus())}};
    if (bench) {
        QJsonArray sizes;
        for (const auto& s : bench->sizes)
            sizes.append(QJsonObject{{"size", static_cast<double>(s.size)}, {"speedup", s.speedup}, {"bruteForce", statsJson(s.bruteForce)},
                                     {"hashMap", statsJson(s.hashMap)}});
        root["benchmark"] = QJsonObject{{"timestamp", QString::fromStdString(bench->timestamp)}, {"buildType", QString::fromStdString(bench->buildType)},
                                        {"compiler", QString::fromStdString(bench->compiler)}, {"timerResolutionNs", bench->timerResolutionNs},
                                        {"repetitions", bench->config.repetitions}, {"seed", static_cast<double>(bench->config.seed)},
                                        {"placement", QString::fromStdString(twosum::placementName(bench->config.placement))},
                                        {"totalSeconds", bench->totalSeconds}, {"sizes", sizes}};
    }
    root["environment"] = environmentText();
    QFile js(dir.filePath("summary.json"));
    if (js.open(QIODevice::WriteOnly | QIODevice::Truncate)) { js.write(QJsonDocument(root).toJson()); out.summaryJson = js.fileName(); }

    if (files) *files = out;
    return true;
}

}  // namespace gui
