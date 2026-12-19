#pragma once
// Builds the technical report (Markdown + PDF), chart images and a JSON summary from real results.

#include <QString>
#include <QStringList>

#include "benchmark/Benchmark.h"
#include "testing/TestSuite.h"

namespace gui {

struct ReportFiles {
    QString directory, markdown, pdf, summaryJson;
    QStringList images;
};

// Writes everything into `directory` (created if needed). `bench` and `tests` may be null: the
// affected sections then say that nothing has been measured yet (a report template).
bool generateReport(const QString& directory, const twosum::BenchmarkResult* bench, const twosum::TestSummary* tests,
                    ReportFiles* files, QString* error);

// Markdown text only (images are referenced by relative name). Exposed for tests.
QString buildReportMarkdown(const twosum::BenchmarkResult* bench, const twosum::TestSummary* tests, const QString& flowBf,
                            const QString& flowHm, const QStringList& chartFiles);

}  // namespace gui
