#pragma once
// Flowcharts of both algorithms, drawn with QPainter (used on screen and in the report).

#include <QImage>
#include <QPointF>
#include <QString>
#include <QVector>
#include <QWidget>

#include "Theme.h"

namespace gui {

struct FlowNode {
    enum Kind { Terminator, Process, Decision } kind = Process;
    QString text;
    QPointF cell;  // grid position (column, row); column 0 is the centre spine
};

struct FlowEdge {
    enum Side { Top, Right, Bottom, Left };
    int from = 0, to = 0;
    Side fromSide = Bottom, toSide = Top;
    QString label;
    QVector<QPointF> via;  // intermediate corner points in grid coordinates
};

struct FlowchartDef {
    QString title;
    QVector<FlowNode> nodes;
    QVector<FlowEdge> edges;
    QSizeF designSize() const;  // size in design units at scale 1
    QColor accent;
};

FlowchartDef bruteForceFlowchart(const Palette& p);
FlowchartDef hashMapFlowchart(const Palette& p);

void paintFlowchart(QPainter& painter, const FlowchartDef& def, const QRectF& target, const Palette& p);
QImage renderFlowchart(const FlowchartDef& def, const Palette& p, int pixelWidth);

class FlowchartWidget : public QWidget {
    Q_OBJECT
public:
    explicit FlowchartWidget(QWidget* parent = nullptr);
    void setDefinition(const FlowchartDef& def);
    QSize sizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int w) const override;

protected:
    void paintEvent(QPaintEvent*) override;

private:
    FlowchartDef def_;
};

}  // namespace gui
