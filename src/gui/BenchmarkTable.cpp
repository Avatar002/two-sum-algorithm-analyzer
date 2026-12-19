#include "BenchmarkTable.h"

#include <QHeaderView>

#include "Theme.h"
#include "UiHelpers.h"
#include "benchmark/TimeFormat.h"

namespace gui {
namespace {

QTableWidgetItem* cell(const QString& text, Qt::Alignment align = Qt::AlignRight | Qt::AlignVCenter,
                       const QString& tip = QString()) {
    auto* it = new QTableWidgetItem(text);
    it->setTextAlignment(align);
    it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    if (!tip.isEmpty()) it->setToolTip(tip);
    return it;
}

QString time(double ns) { return QString::fromStdString(twosum::formatDuration(ns)); }
QString exact(double ns) { return QString::number(ns, 'f', 1) + " ns"; }
QString speedupText(double s) { return QString::number(s, 'f', s >= 100 ? 0 : 2) + "\u00D7"; }

}  // namespace

BenchmarkTable::BenchmarkTable(Mode mode, QWidget* parent) : QTableWidget(parent), mode_(mode) {
    setEditTriggers(NoEditTriggers);
    setSelectionBehavior(SelectRows);
    setAlternatingRowColors(false);
    verticalHeader()->setVisible(false);
    verticalHeader()->setDefaultSectionSize(mode == Mode::Full ? 34 : 38);
    horizontalHeader()->setHighlightSections(false);
    setShowGrid(true);
    setFocusPolicy(Qt::NoFocus);
    configureColumns();
}

void BenchmarkTable::configureColumns() {
    QStringList headers;
    if (mode_ == Mode::Full) {
        headers << "Dataset size" << "Algorithm";
        for (int t = 1; t <= reps_; ++t) headers << QString("Trial %1").arg(t);
        headers << "Average" << "Speedup";
    } else {
        headers << "Dataset size" << "Brute Force (avg)" << "Hash Map (avg)" << "Speedup";
    }
    setColumnCount(headers.size());
    setHorizontalHeaderLabels(headers);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    if (mode_ == Mode::Full) {
        horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    }
}

void BenchmarkTable::reset(int repetitions) {
    clearSpans();
    setRowCount(0);
    reps_ = repetitions;
    unreliable_ = false;
    configureColumns();
}

void BenchmarkTable::setResult(const twosum::BenchmarkResult& r) {
    reset(r.config.repetitions);
    for (const auto& s : r.sizes) appendSize(s);
}

void BenchmarkTable::appendSize(const twosum::SizeBenchmark& s) {
    const Palette& pal = currentPalette();
    const QString size = ui::formatInt(static_cast<long long>(s.size));
    const bool unrel = s.bruteForce.belowTimerReliability || s.hashMap.belowTimerReliability;
    unreliable_ = unreliable_ || unrel;
    const QString note = "\n(shorter than 10x the timer resolution: limited precision)";

    if (mode_ == Mode::Summary) {
        const int row = rowCount();
        insertRow(row);
        setItem(row, 0, cell(size, Qt::AlignLeft | Qt::AlignVCenter));
        setItem(row, 1, cell(time(s.bruteForce.stats.average), Qt::AlignRight | Qt::AlignVCenter, exact(s.bruteForce.stats.average)));
        setItem(row, 2, cell(time(s.hashMap.stats.average) + (s.hashMap.belowTimerReliability ? " \u2020" : ""),
                             Qt::AlignRight | Qt::AlignVCenter, exact(s.hashMap.stats.average) + (s.hashMap.belowTimerReliability ? note : "")));
        auto* sp = cell(speedupText(s.speedup));
        sp->setForeground(s.speedup >= 1 ? pal.success : pal.danger);
        setItem(row, 3, sp);
        return;
    }

    const int row = rowCount();
    insertRow(row);
    insertRow(row + 1);
    auto fill = [&](int r, const twosum::AlgorithmTiming& t, const QColor& color, const QString& name) {
        auto* nameItem = cell(name, Qt::AlignLeft | Qt::AlignVCenter);
        nameItem->setForeground(color);
        QFont f = nameItem->font();
        f.setBold(true);
        nameItem->setFont(f);
        setItem(r, 1, nameItem);
        for (int k = 0; k < reps_; ++k) {
            if (k < static_cast<int>(t.trialsNs.size()))
                setItem(r, 2 + k, cell(time(t.trialsNs[static_cast<std::size_t>(k)]), Qt::AlignRight | Qt::AlignVCenter,
                                       exact(t.trialsNs[static_cast<std::size_t>(k)])));
            else
                setItem(r, 2 + k, cell("-"));
        }
        auto* avg = cell(time(t.stats.average) + (t.belowTimerReliability ? " \u2020" : ""), Qt::AlignRight | Qt::AlignVCenter,
                         exact(t.stats.average) + "  (min " + exact(t.stats.min) + ", max " + exact(t.stats.max) + ", sd " +
                             exact(t.stats.stddev) + ")" + (t.belowTimerReliability ? note : ""));
        QFont avgFont = avg->font();
        avgFont.setBold(true);
        avg->setFont(avgFont);
        setItem(r, 2 + reps_, avg);
    };
    fill(row, s.bruteForce, pal.brute, "Brute Force");
    fill(row + 1, s.hashMap, pal.hash, "Hash Map");
    setItem(row, 0, cell(size, Qt::AlignLeft | Qt::AlignVCenter));
    setSpan(row, 0, 2, 1);
    auto* sp = cell(speedupText(s.speedup), Qt::AlignCenter, QString("Brute Force average / Hash Map average = %1").arg(s.speedup, 0, 'f', 3));
    sp->setForeground(s.speedup >= 1 ? pal.success : pal.danger);
    QFont spFont = sp->font();
    spFont.setBold(true);
    sp->setFont(spFont);
    setItem(row, 3 + reps_, sp);
    setSpan(row, 3 + reps_, 2, 1);
}

}  // namespace gui
