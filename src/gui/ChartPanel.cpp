#include "ChartPanel.h"

#include <QHBoxLayout>
#include <QPainter>
#include <QVBoxLayout>

#include "UiHelpers.h"

namespace gui {

ChartPanel::ChartPanel(ChartKind kind, QWidget* parent) : QFrame(parent), kind_(kind) {
    setProperty("card", true);
    setMinimumHeight(400);
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(14, 10, 14, 12);
    v->setSpacing(6);

    if (kind == ChartKind::TrialTimes) {
        auto* row = new QHBoxLayout;
        row->addWidget(ui::label("Dataset size", "muted"));
        sizeBox_ = new QComboBox;
        row->addWidget(sizeBox_);
        row->addStretch(1);
        v->addLayout(row);
        connect(sizeBox_, &QComboBox::currentIndexChanged, this, [this] { rebuild(); });
    }

    auto* holder = new QWidget;
    stack_ = new QStackedLayout(holder);
    view_ = new QChartView;
    view_->setRenderHint(QPainter::Antialiasing);
    view_->setFrameShape(QFrame::NoFrame);
    auto* es = new ui::EmptyState(chartTitle(kind) + "\n\nNo benchmark data yet. Run a benchmark in the Benchmark Lab and this chart will show the measured values.");
    empty_ = es;
    stack_->addWidget(empty_);
    stack_->addWidget(view_);
    v->addWidget(holder, 1);
    stack_->setCurrentWidget(empty_);
}

void ChartPanel::setResult(const twosum::BenchmarkResult* result) {
    if (result) copy_ = *result;  // the panel keeps its own copy: charts are rebuilt on theme changes
    result_ = result ? &copy_ : nullptr;
    if (sizeBox_) {
        const int keep = sizeBox_->currentIndex();
        QSignalBlocker b(sizeBox_);
        sizeBox_->clear();
        if (result_)
            for (const auto& s : result_->sizes) sizeBox_->addItem("n = " + ui::formatInt(static_cast<long long>(s.size)));
        if (sizeBox_->count()) sizeBox_->setCurrentIndex(keep >= 0 && keep < sizeBox_->count() ? keep : sizeBox_->count() - 1);
        sizeBox_->setEnabled(sizeBox_->count() > 0);
    }
    rebuild();
}

void ChartPanel::refreshTheme() { rebuild(); }

void ChartPanel::rebuild() {
    if (!result_ || result_->sizes.empty()) {
        stack_->setCurrentWidget(empty_);
        return;
    }
    QChart* old = view_->chart();
    view_->setChart(buildChart(kind_, *result_, currentPalette(), sizeBox_ ? sizeBox_->currentIndex() : -1));
    view_->setBackgroundBrush(currentPalette().surface);
    delete old;
    stack_->setCurrentWidget(view_);
}

QImage ChartPanel::grabImage(QSize size) const {
    if (!result_) return {};
    return renderChartImage(kind_, *result_, currentPalette(), size, sizeBox_ ? sizeBox_->currentIndex() : -1);
}

}  // namespace gui
