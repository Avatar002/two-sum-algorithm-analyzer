#pragma once
// A card holding one chart, with an empty state when no benchmark exists yet.

#include <QChartView>
#include <QComboBox>
#include <QFrame>
#include <QStackedLayout>

#include "ChartFactory.h"

namespace gui {

class ChartPanel : public QFrame {
    Q_OBJECT
public:
    explicit ChartPanel(ChartKind kind, QWidget* parent = nullptr);
    // nullptr or an empty result shows the empty state.
    void setResult(const twosum::BenchmarkResult* result);
    void refreshTheme();
    QImage grabImage(QSize size) const;

private:
    void rebuild();
    ChartKind kind_;
    const twosum::BenchmarkResult* result_ = nullptr;
    twosum::BenchmarkResult copy_;
    QStackedLayout* stack_;
    QChartView* view_;
    QWidget* empty_;
    QComboBox* sizeBox_ = nullptr;
};

}  // namespace gui
