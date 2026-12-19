#include "ReportsPage.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QUrl>
#include <QVBoxLayout>

#include "IconFactory.h"
#include "ReportGenerator.h"
#include "UiHelpers.h"
#include "benchmark/TimeFormat.h"

namespace gui {

ReportsPage::ReportsPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Reports", "Benchmark summary, charts, CSV export and the generated technical report.");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    const Palette& pal = currentPalette();
    auto* csvBtn = ui::button("Export CSV", makeIcon(Icon::Download, pal.textMuted));
    csvBtn->setObjectName("exportCsv");
    auto* repBtn = ui::button("Generate Report", makeIcon(Icon::Document, pal.onAccent), true);
    repBtn->setObjectName("generateReport");
    page.headerActions->addWidget(csvBtn);
    page.headerActions->addWidget(repBtn);
    connect(csvBtn, &QPushButton::clicked, this, &ReportsPage::exportCsvInteractive);
    connect(repBtn, &QPushButton::clicked, this, &ReportsPage::generateReportInteractive);

    message_ = ui::label("", "ok");
    message_->setObjectName("reportMessage");
    message_->setWordWrap(true);
    message_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    message_->hide();
    page.body->addWidget(message_);

    empty_ = new ui::EmptyState("No benchmark results yet. Run a benchmark in the Benchmark Lab; its summary table appears here and can be exported.");
    page.body->addWidget(empty_);

    QVBoxLayout* sl = nullptr;
    QFrame* summary = ui::titledCard("Benchmark summary", &sl);
    summaryHost_ = summary;
    meta_ = ui::label("", "muted");
    meta_->setWordWrap(true);
    sl->addWidget(meta_);
    table_ = new BenchmarkTable(BenchmarkTable::Mode::Full);
    table_->setObjectName("reportTable");
    sl->addWidget(table_);
    page.body->addWidget(summary);

    auto* grid = new QGridLayout;
    grid->setSpacing(18);
    const ChartKind kinds[] = {ChartKind::TrialTimes, ChartKind::TimeVsSize, ChartKind::AverageComparison, ChartKind::SpeedupComparison};
    for (int i = 0; i < 4; ++i) {
        auto* c = new ChartPanel(kinds[i]);
        c->setObjectName(QString("chart%1").arg(i + 1));
        charts_ << c;
        grid->addWidget(c, i / 2, i % 2);
    }
    page.body->addLayout(grid);
    page.body->addStretch(1);

    connect(controller_, &AppController::benchmarkUpdated, this, &ReportsPage::refresh);
    refresh();
}

void ReportsPage::refreshTheme() { refresh(); }

void ReportsPage::refresh() {
    const auto& b = controller_->benchmark();
    empty_->setVisible(!b);
    summaryHost_->setVisible(b.has_value());
    if (b) {
        table_->setResult(*b);
        table_->setFixedHeight(table_->horizontalHeader()->height() + table_->rowCount() * table_->verticalHeader()->defaultSectionSize() + 4);
        QStringList sizes;
        for (auto s : b->config.sizes) sizes << ui::formatInt(static_cast<long long>(s));
        meta_->setText(QString("Run at %1  |  sizes %2  |  %3 trials per algorithm  |  seed %4  |  %5  |  timer resolution about %6%7")
                           .arg(QString::fromStdString(b->timestamp), sizes.join(", ")).arg(b->config.repetitions).arg(b->config.seed)
                           .arg(QString::fromStdString(b->buildType), QString::fromStdString(twosum::formatDuration(b->timerResolutionNs)),
                                table_->hasUnreliableTimings() ? "  |  \u2020 = trials below 10x timer resolution" : ""));
    }
    for (ChartPanel* c : charts_) c->setResult(b ? &*b : nullptr);
}

void ReportsPage::setMessage(const QString& text, bool error) {
    message_->setText(text);
    ui::setRole(message_, error ? "error" : "ok");
    message_->show();
}

bool ReportsPage::exportCsvTo(const QString& path) {
    QString err;
    if (!controller_->exportCsv(path, &err)) {
        setMessage(err, true);
        return false;
    }
    controller_->rememberExportDir(QFileInfo(path).absolutePath());
    setMessage("CSV exported to " + QDir::toNativeSeparators(path), false);
    return true;
}

void ReportsPage::exportCsvInteractive() {
    if (!controller_->benchmark()) {
        QMessageBox::information(this, "Export CSV", "There are no benchmark results to export yet. Run a benchmark first.");
        return;
    }
    const QString def = QDir(controller_->defaultExportDir()).filePath("twosum_benchmark_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".csv");
    const QString path = QFileDialog::getSaveFileName(this, "Export benchmark results", def, "CSV files (*.csv)");
    if (path.isEmpty()) return;
    if (exportCsvTo(path))
        QMessageBox::information(this, "Export CSV", "The measured results were saved to:\n" + QDir::toNativeSeparators(path));
    else
        QMessageBox::warning(this, "Export CSV", message_->text());
}

bool ReportsPage::generateReportInto(const QString& directory) {
    ReportFiles files;
    QString err;
    const auto& b = controller_->benchmark();
    const auto& t = controller_->tests();
    if (!generateReport(directory, b ? &*b : nullptr, t ? &*t : nullptr, &files, &err)) {
        setMessage(err, true);
        return false;
    }
    controller_->rememberExportDir(QFileInfo(directory).absolutePath());
    QString text = "Report written to " + QDir::toNativeSeparators(files.directory) + "\n(Technical_Report.md, Technical_Report.pdf, summary.json, charts/)";
    if (!b) text += "\nNo benchmark had been run, so the report is a template without measured data.";
    if (!t) text += "\nThe tests had not been run, so the testing sections are empty.";
    setMessage(text, false);
    return true;
}

void ReportsPage::generateReportInteractive() {
    const QString base = QFileDialog::getExistingDirectory(this, "Choose where to create the report folder", controller_->defaultExportDir());
    if (base.isEmpty()) return;
    const QString dir = QDir(base).filePath("TwoSum_Report_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));
    if (generateReportInto(dir)) {
        if (QMessageBox::question(this, "Generate report", "The report was created:\n" + QDir::toNativeSeparators(dir) + "\n\nOpen the folder?") == QMessageBox::Yes)
            QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
    } else {
        QMessageBox::warning(this, "Generate report", message_->text());
    }
}

}  // namespace gui
