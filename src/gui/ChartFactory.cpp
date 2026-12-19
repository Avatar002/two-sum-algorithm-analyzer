#include "ChartFactory.h"

#include <QBarCategoryAxis>
#include <QBarSeries>
#include <QBarSet>
#include <QCategoryAxis>
#include <QChartView>
#include <QGraphicsScene>
#include <QLineSeries>
#include <QPainter>
#include <QToolTip>
#include <QtMath>

#include "UiHelpers.h"
#include "benchmark/TimeFormat.h"

namespace gui {
namespace {

QString compactTimeLabel(int e) {
    static const char* units[] = {"ns", "\u00B5s", "ms", "s"};
    const int unit = e >= 9 ? 3 : e >= 6 ? 2 : e >= 3 ? 1 : 0;
    const int rem = e - unit * 3;
    return QString::number(qRound64(std::pow(10.0, rem))) + " " + QString::fromUtf8(units[unit]);
}

QString trimmed(double v, int decimals = 2) {
    QString s = QString::number(v, 'f', decimals);
    if (s.contains('.')) { while (s.endsWith('0')) s.chop(1); if (s.endsWith('.')) s.chop(1); }
    return s;
}

QString timeText(double ns) { return QString::fromStdString(twosum::formatDuration(ns)); }

QString compactSizeLabel(std::size_t n) {
    if (n == 1000) return "1K";
    if (n == 10000) return "10K";
    if (n == 50000) return "50K";
    if (n == 100000) return "100K";
    if (n >= 1000 && n % 1000 == 0) return QString::number(static_cast<double>(n) / 1000.0, 'g', 4) + "K";
    return ui::formatInt(static_cast<long long>(n));
}

struct LogAxis {
    QCategoryAxis* axis = nullptr;
    double base = 0;  // plotted value = log10(real) - base
    double plot(double real) const { return std::log10(std::max(real, 1e-3)) - base; }
};

void styleAxis(QAbstractAxis* a, const Palette& p, const QString& title) {
    a->setLabelsBrush(p.textMuted);
    a->setLabelsFont(uiFont(11));
    a->setLinePen(QPen(p.borderStrong, 1));
    a->setGridLinePen(QPen(p.border, 1));
    a->setTitleText(title);
    a->setTitleBrush(p.textMuted);
    a->setTitleFont(uiFont(11));
}

// Time axis: ticks at powers of ten from ns up to s.
LogAxis makeTimeAxis(double minNs, double maxNs, const Palette& p, const QString& title) {
    LogAxis la;
    const int lo = std::max(0, static_cast<int>(std::floor(std::log10(std::max(minNs, 1.0)))));
    int hi = static_cast<int>(std::ceil(std::log10(std::max(maxNs, 1.0))));
    if (hi <= lo) hi = lo + 1;
    la.base = lo - 0.25;
    la.axis = new QCategoryAxis;
    la.axis->setStartValue(0);
    for (int e = lo; e <= hi; ++e) la.axis->append(compactTimeLabel(e), e - la.base);
    la.axis->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
    la.axis->setRange(0, hi - la.base + 0.15);
    styleAxis(la.axis, p, title);
    return la;
}

void styleChart(QChart* c, const QString& title, const Palette& p) {
    c->setAnimationOptions(QChart::NoAnimation);
    c->setBackgroundBrush(p.surface);
    c->setBackgroundPen(Qt::NoPen);
    c->setBackgroundRoundness(0);
    c->setTitle(title);
    c->setTitleBrush(p.text);
    QFont tf = uiFont(14);
    tf.setBold(true);
    c->setTitleFont(tf);
    c->setMargins(QMargins(16, 8, 16, 16));
    c->legend()->setVisible(true);
    c->legend()->setAlignment(Qt::AlignBottom);
    c->legend()->setLabelColor(p.text);
    c->legend()->setFont(uiFont(12));
}

void getTimeRange(const twosum::BenchmarkResult& r, bool trialsAreData, int sizeIndex, double& mn, double& mx) {
    mn = 1e300; mx = 0;
    auto take = [&](double v) { if (v > 0) { mn = std::min(mn, v); mx = std::max(mx, v); } };
    for (std::size_t i = 0; i < r.sizes.size(); ++i) {
        if (trialsAreData && static_cast<int>(i) != sizeIndex) continue;
        const auto& s = r.sizes[i];
        if (trialsAreData) {
            for (double v : s.bruteForce.trialsNs) take(v);
            for (double v : s.hashMap.trialsNs) take(v);
        } else {
            take(s.bruteForce.stats.average);
            take(s.hashMap.stats.average);
        }
    }
    if (mx <= 0) { mn = 1; mx = 10; }
}

QBarSet* barSet(const QString& name, const QColor& c) {
    auto* s = new QBarSet(name);
    s->setColor(c);
    s->setBorderColor(c);
    return s;
}

}  // namespace

QString chartTitle(ChartKind k) {
    switch (k) {
        case ChartKind::TrialTimes: return "Brute Force vs Hash Map: execution time per trial";
        case ChartKind::TimeVsSize: return "Execution time vs dataset size";
        case ChartKind::AverageComparison: return "Average execution time comparison";
        case ChartKind::SpeedupComparison: return "Speedup of Hash Map over Brute Force";
    }
    return {};
}

QChart* buildChart(ChartKind kind, const twosum::BenchmarkResult& r, const Palette& p, int sizeIndex) {
    auto* chart = new QChart;
    if (r.sizes.empty()) { styleChart(chart, chartTitle(kind), p); return chart; }
    const int count = static_cast<int>(r.sizes.size());
    if (sizeIndex < 0 || sizeIndex >= count) sizeIndex = count - 1;
    auto sizeLabel = [](std::size_t n) { return compactSizeLabel(n); };

    if (kind == ChartKind::TrialTimes) {
        const auto& s = r.sizes[static_cast<std::size_t>(sizeIndex)];
        double mn, mx;
        getTimeRange(r, true, sizeIndex, mn, mx);
        styleChart(chart, QString("Execution time per trial (n = %1)").arg(sizeLabel(s.size)), p);
        LogAxis ya = makeTimeAxis(mn, mx, p, "Execution time (log scale)");
        auto* bf = barSet("Brute Force", p.brute);
        auto* hm = barSet("Hash Map", p.hash);
        QStringList cats;
        const std::size_t trials = std::min(s.bruteForce.trialsNs.size(), s.hashMap.trialsNs.size());
        for (std::size_t t = 0; t < trials; ++t) {
            cats << QString("Trial %1").arg(t + 1);
            *bf << ya.plot(s.bruteForce.trialsNs[t]);
            *hm << ya.plot(s.hashMap.trialsNs[t]);
        }
        auto* series = new QBarSeries;
        series->append(bf);
        series->append(hm);
        series->setBarWidth(0.7);
        chart->addSeries(series);
        auto* xa = new QBarCategoryAxis;
        xa->append(cats);
        styleAxis(xa, p, "Trial");
        chart->addAxis(xa, Qt::AlignBottom);
        chart->addAxis(ya.axis, Qt::AlignLeft);
        series->attachAxis(xa);
        series->attachAxis(ya.axis);
        const auto bfT = s.bruteForce.trialsNs, hmT = s.hashMap.trialsNs;
        QObject::connect(series, &QBarSeries::hovered, chart, [=](bool on, int idx, QBarSet* set) {
            if (!on || idx < 0 || idx >= static_cast<int>(trials)) return;
            const bool isBf = set == bf;
            QToolTip::showText(QCursor::pos(), QString("%1, trial %2: %3").arg(isBf ? "Brute Force" : "Hash Map").arg(idx + 1)
                                                   .arg(timeText((isBf ? bfT : hmT)[static_cast<std::size_t>(idx)])));
        });
    } else if (kind == ChartKind::AverageComparison) {
        double mn, mx;
        getTimeRange(r, false, 0, mn, mx);
        styleChart(chart, chartTitle(kind), p);
        LogAxis ya = makeTimeAxis(mn, mx, p, "Average time (log scale)");
        auto* bf = barSet("Brute Force", p.brute);
        auto* hm = barSet("Hash Map", p.hash);
        QStringList cats;
        QVector<double> bfV, hmV;
        for (const auto& s : r.sizes) {
            cats << "n = " + sizeLabel(s.size);
            *bf << ya.plot(s.bruteForce.stats.average);
            *hm << ya.plot(s.hashMap.stats.average);
            bfV << s.bruteForce.stats.average;
            hmV << s.hashMap.stats.average;
        }
        auto* series = new QBarSeries;
        series->append(bf);
        series->append(hm);
        chart->addSeries(series);
        auto* xa = new QBarCategoryAxis;
        xa->append(cats);
        styleAxis(xa, p, "Dataset size");
        chart->addAxis(xa, Qt::AlignBottom);
        chart->addAxis(ya.axis, Qt::AlignLeft);
        series->attachAxis(xa);
        series->attachAxis(ya.axis);
        QObject::connect(series, &QBarSeries::hovered, chart, [=](bool on, int idx, QBarSet* set) {
            if (!on || idx < 0 || idx >= bfV.size()) return;
            const bool isBf = set == bf;
            QToolTip::showText(QCursor::pos(), QString("%1, %2: average %3").arg(isBf ? "Brute Force" : "Hash Map").arg(cats[idx])
                                                   .arg(timeText(isBf ? bfV[idx] : hmV[idx])));
        });
    } else if (kind == ChartKind::TimeVsSize) {
        double mn, mx;
        getTimeRange(r, false, 0, mn, mx);
        styleChart(chart, chartTitle(kind), p);
        LogAxis ya = makeTimeAxis(mn, mx, p, "Average time (log scale)");
        auto* bf = new QLineSeries;
        auto* hm = new QLineSeries;
        bf->setName("Brute Force");
        hm->setName("Hash Map");
        bf->setPen(QPen(p.brute, 2.4));
        hm->setPen(QPen(p.hash, 2.4));
        bf->setPointsVisible(true);
        hm->setPointsVisible(true);
        bf->setMarkerSize(7);
        hm->setMarkerSize(7);
        auto* xa = new QCategoryAxis;
        const double xmin = std::log10(static_cast<double>(r.sizes.front().size)) - 0.2;
        const double xmax = std::log10(static_cast<double>(r.sizes.back().size)) + 0.2;
        xa->setStartValue(xmin);
        QVector<double> xs, bfV, hmV;
        for (const auto& s : r.sizes) {
            const double x = std::log10(static_cast<double>(s.size));
            xs << x;
            bfV << s.bruteForce.stats.average;
            hmV << s.hashMap.stats.average;
            bf->append(x, ya.plot(s.bruteForce.stats.average));
            hm->append(x, ya.plot(s.hashMap.stats.average));
            xa->append(sizeLabel(s.size), x);
        }
        xa->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
        xa->setRange(xmin, xmax);
        styleAxis(xa, p, "Dataset size n (log scale)");
        chart->addSeries(bf);
        chart->addSeries(hm);
        chart->addAxis(xa, Qt::AlignBottom);
        chart->addAxis(ya.axis, Qt::AlignLeft);
        for (auto* s : {bf, hm}) { s->attachAxis(xa); s->attachAxis(ya.axis); }
        auto hover = [=](QLineSeries* series, const QVector<double>& vals, const QString& name) {
            QObject::connect(series, &QLineSeries::hovered, chart, [=](const QPointF& pt, bool on) {
                if (!on) return;
                for (int i = 0; i < xs.size(); ++i)
                    if (std::abs(xs[i] - pt.x()) < 1e-6)
                        QToolTip::showText(QCursor::pos(), QString("%1, n = %2: %3").arg(name).arg(ui::formatInt(qRound64(std::pow(10.0, xs[i])))).arg(timeText(vals[i])));
            });
        };
        hover(bf, bfV, "Brute Force");
        hover(hm, hmV, "Hash Map");
    } else {  // SpeedupComparison
        styleChart(chart, chartTitle(kind), p);
        double lmin = 0, lmax = 0;
        QVector<double> sp;
        for (const auto& s : r.sizes) {
            const double v = std::max(s.speedup, 1e-3);
            sp << v;
            lmin = std::min(lmin, std::log10(v));
            lmax = std::max(lmax, std::log10(v));
        }
        const int lo = static_cast<int>(std::floor(lmin)), hi = std::max(1, static_cast<int>(std::ceil(lmax)));
        auto* ya = new QCategoryAxis;
        ya->setStartValue(lo - 0.3);
        for (int e = lo; e <= hi; ++e) ya->append(trimmed(std::pow(10.0, e), 3) + "\u00D7", e);
        ya->setLabelsPosition(QCategoryAxis::AxisLabelsPositionOnValue);
        ya->setRange(lo - 0.3, hi + 0.3);
        styleAxis(ya, p, "Speedup (log scale, 1\u00D7 = equal)");
        auto* set = barSet("Speedup (Brute Force \u00F7 Hash Map)", p.hash);
        QStringList cats;
        for (int i = 0; i < sp.size(); ++i) {
            *set << std::log10(sp[i]);
            cats << QString("%1: %2\u00D7").arg(sizeLabel(r.sizes[static_cast<std::size_t>(i)].size)).arg(trimmed(sp[i], sp[i] >= 100 ? 0 : 2));
        }
        auto* series = new QBarSeries;
        series->append(set);
        chart->addSeries(series);
        auto* xa = new QBarCategoryAxis;
        xa->append(cats);
        styleAxis(xa, p, "Dataset size n: speedup");
        chart->addAxis(xa, Qt::AlignBottom);
        chart->addAxis(ya, Qt::AlignLeft);
        series->attachAxis(xa);
        series->attachAxis(ya);
        chart->legend()->setVisible(false);
        QObject::connect(series, &QBarSeries::hovered, chart, [=](bool on, int idx, QBarSet*) {
            if (on && idx >= 0 && idx < sp.size())
                QToolTip::showText(QCursor::pos(), QString("%1\nSpeedup: %2\u00D7 (%3)").arg("n = " + cats[idx].section(':', 0, 0)).arg(trimmed(sp[idx], 2))
                                                       .arg(sp[idx] >= 1 ? "Hash Map faster" : "Brute Force faster"));
        });
    }
    return chart;
}

QImage renderChartImage(ChartKind kind, const twosum::BenchmarkResult& r, const Palette& p, QSize size, int sizeIndex) {
    // The view is never shown, so the chart is laid out explicitly and the scene rendered directly.
    QChart* chart = buildChart(kind, r, p, sizeIndex);
    QChartView view(chart);
    view.setRenderHint(QPainter::Antialiasing);
    const QRectF area(QPointF(0, 0), QSizeF(size));
    chart->setGeometry(area);
    view.scene()->setSceneRect(area);
    QImage img(size, QImage::Format_ARGB32_Premultiplied);
    img.fill(p.surface);
    QPainter painter(&img);
    painter.setRenderHint(QPainter::Antialiasing);
    view.scene()->render(&painter, area, area);
    return img;
}

}  // namespace gui
