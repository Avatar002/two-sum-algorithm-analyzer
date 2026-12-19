#include "FlowchartWidget.h"

#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace gui {
namespace {
constexpr qreal kCellW = 230;
constexpr qreal kCellH = 76;
constexpr qreal kMarginX = 20;
constexpr qreal kMarginY = 16;

QSizeF nodeSize(FlowNode::Kind k) {
    switch (k) {
        case FlowNode::Terminator: return {176, 40};
        case FlowNode::Process: return {176, 46};
        case FlowNode::Decision: return {200, 64};
    }
    return {176, 46};
}

QPointF toDesign(QPointF cell) {
    // column -1..1 maps to three columns; row maps down
    return {kMarginX + (cell.x() + 1.5) * kCellW, kMarginY + (cell.y() + 0.5) * kCellH};
}

QPointF anchor(const FlowNode& n, FlowEdge::Side side) {
    const QPointF c = toDesign(n.cell);
    const QSizeF s = nodeSize(n.kind);
    switch (side) {
        case FlowEdge::Top: return {c.x(), c.y() - s.height() / 2};
        case FlowEdge::Bottom: return {c.x(), c.y() + s.height() / 2};
        case FlowEdge::Left: return {c.x() - s.width() / 2, c.y()};
        case FlowEdge::Right: return {c.x() + s.width() / 2, c.y()};
    }
    return c;
}

FlowNode node(FlowNode::Kind k, const QString& text, qreal col, qreal row) {
    FlowNode n;
    n.kind = k;
    n.text = text;
    n.cell = {col, row};
    return n;
}

FlowEdge edge(int from, FlowEdge::Side fs, int to, FlowEdge::Side ts, const QString& label = QString(),
              QVector<QPointF> via = {}) {
    FlowEdge e;
    e.from = from; e.fromSide = fs; e.to = to; e.toSide = ts; e.label = label; e.via = std::move(via);
    return e;
}

}  // namespace

QSizeF FlowchartDef::designSize() const {
    qreal maxRow = 0;
    for (const auto& n : nodes) maxRow = std::max(maxRow, n.cell.y());
    return {kMarginX * 2 + 3 * kCellW, kMarginY * 2 + (maxRow + 1) * kCellH + 28};
}

FlowchartDef bruteForceFlowchart(const Palette& p) {
    using K = FlowNode::Kind;
    using S = FlowEdge;
    FlowchartDef d;
    d.title = "Brute Force";
    d.accent = p.brute;
    d.nodes = {
        node(K::Terminator, "Start", 0, 0),                               // 0
        node(K::Process, "Read nums[0..n-1] and target", 0, 1),            // 1
        node(K::Process, "i \u2190 0", 0, 2),                              // 2
        node(K::Decision, "i < n - 1 ?", 0, 3),                            // 3
        node(K::Process, "j \u2190 i + 1", 0, 4),                          // 4
        node(K::Decision, "j < n ?", 0, 5),                                // 5
        node(K::Decision, "nums[i] + nums[j] = target ?", 0, 6),           // 6
        node(K::Process, "j \u2190 j + 1", 0, 7),                          // 7
        node(K::Process, "i \u2190 i + 1", 1, 5),                          // 8
        node(K::Terminator, "No Solution Found", -1, 3),                   // 9
        node(K::Terminator, "Return (i, j)", 1, 6),                        // 10
    };
    d.edges = {
        edge(0, S::Bottom, 1, S::Top), edge(1, S::Bottom, 2, S::Top), edge(2, S::Bottom, 3, S::Top),
        edge(3, S::Bottom, 4, S::Top, "Yes"), edge(3, S::Left, 9, S::Right, "No"),
        edge(4, S::Bottom, 5, S::Top),
        edge(5, S::Bottom, 6, S::Top, "Yes"), edge(5, S::Right, 8, S::Left, "No"),
        edge(6, S::Right, 10, S::Left, "Yes"), edge(6, S::Bottom, 7, S::Top, "No"),
        edge(7, S::Left, 5, S::Left, "", {{-0.8, 7}, {-0.8, 5}}),
        edge(8, S::Top, 3, S::Right, "", {{1, 3}}),
    };
    return d;
}

FlowchartDef hashMapFlowchart(const Palette& p) {
    using K = FlowNode::Kind;
    using S = FlowEdge;
    FlowchartDef d;
    d.title = "Hash Map (one pass)";
    d.accent = p.hash;
    d.nodes = {
        node(K::Terminator, "Start", 0, 0),                                 // 0
        node(K::Process, "Read nums[0..n-1] and target", 0, 1),              // 1
        node(K::Process, "seen \u2190 empty hash map", 0, 2),                // 2
        node(K::Process, "i \u2190 0", 0, 3),                                // 3
        node(K::Decision, "i < n ?", 0, 4),                                  // 4
        node(K::Process, "need \u2190 target - nums[i]", 0, 5),              // 5
        node(K::Decision, "need in seen ?", 0, 6),                           // 6
        node(K::Process, "store nums[i] \u2192 i (if absent)", 0, 7),        // 7
        node(K::Process, "i \u2190 i + 1", 0, 8),                            // 8
        node(K::Terminator, "No Solution Found", 1, 4),                      // 9
        node(K::Terminator, "Return (seen[need], i)", 1, 6),                 // 10
    };
    d.edges = {
        edge(0, S::Bottom, 1, S::Top), edge(1, S::Bottom, 2, S::Top), edge(2, S::Bottom, 3, S::Top),
        edge(3, S::Bottom, 4, S::Top),
        edge(4, S::Bottom, 5, S::Top, "Yes"), edge(4, S::Right, 9, S::Left, "No"),
        edge(5, S::Bottom, 6, S::Top),
        edge(6, S::Right, 10, S::Left, "Yes"), edge(6, S::Bottom, 7, S::Top, "No"),
        edge(7, S::Bottom, 8, S::Top),
        edge(8, S::Left, 4, S::Left, "", {{-0.8, 8}, {-0.8, 4}}),
    };
    return d;
}

void paintFlowchart(QPainter& painter, const FlowchartDef& def, const QRectF& target, const Palette& pal) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QSizeF design = def.designSize();
    const qreal scale = std::min(target.width() / design.width(), target.height() / design.height());
    painter.translate(target.left() + (target.width() - design.width() * scale) / 2, target.top());
    painter.scale(scale, scale);

    QFont f = uiFont(13);
    f.setPixelSize(13);
    painter.setFont(f);

    // title
    painter.setPen(def.accent);
    QFont tf = f;
    tf.setBold(true);
    tf.setPixelSize(15);
    painter.setFont(tf);
    painter.drawText(QRectF(kMarginX, 0, design.width(), 22), Qt::AlignLeft | Qt::AlignVCenter, def.title);
    painter.translate(0, 18);
    painter.setFont(f);

    // edges first, so that nodes cover line ends
    const QPen edgePen(pal.textMuted, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    for (const FlowEdge& e : def.edges) {
        QVector<QPointF> pts;
        pts << anchor(def.nodes[e.from], e.fromSide);
        for (const QPointF& v : e.via) pts << toDesign(v);
        pts << anchor(def.nodes[e.to], e.toSide);
        painter.setPen(edgePen);
        painter.setBrush(Qt::NoBrush);
        QPainterPath path(pts.first());
        for (int i = 1; i < pts.size(); ++i) path.lineTo(pts[i]);
        painter.drawPath(path);

        // arrow head
        const QPointF tip = pts.last();
        const QPointF prev = pts[pts.size() - 2];
        const qreal ang = std::atan2(tip.y() - prev.y(), tip.x() - prev.x());
        QPolygonF head;
        head << tip << tip - QPointF(std::cos(ang - 0.45) * 9, std::sin(ang - 0.45) * 9)
             << tip - QPointF(std::cos(ang + 0.45) * 9, std::sin(ang + 0.45) * 9);
        painter.setBrush(pal.textMuted);
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(head);

        if (!e.label.isEmpty()) {
            const QPointF a = pts[0], b = pts[1];
            const bool vertical = std::abs(a.x() - b.x()) < 0.5;
            QRectF r = vertical ? QRectF(a.x() + 6, a.y() + 1, 34, 16) : QRectF(a.x() + 4, a.y() - 19, 34, 16);
            if (!vertical && b.x() < a.x()) r.moveLeft(a.x() - 38);
            painter.setPen(pal.textMuted);
            QFont lf = f;
            lf.setPixelSize(12);
            painter.setFont(lf);
            painter.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, e.label);
            painter.setFont(f);
        }
    }

    // nodes
    for (const FlowNode& n : def.nodes) {
        const QPointF c = toDesign(n.cell);
        const QSizeF s = nodeSize(n.kind);
        const QRectF r(c.x() - s.width() / 2, c.y() - s.height() / 2, s.width(), s.height());
        QColor fill = pal.surfaceAlt;
        QColor border = pal.borderStrong;
        if (n.kind == FlowNode::Terminator) { border = def.accent; fill = QColor(def.accent.red(), def.accent.green(), def.accent.blue(), 36); }
        if (n.kind == FlowNode::Decision) border = def.accent;
        painter.setPen(QPen(border, 1.6));
        painter.setBrush(fill);
        if (n.kind == FlowNode::Terminator) {
            painter.drawRoundedRect(r, s.height() / 2, s.height() / 2);
        } else if (n.kind == FlowNode::Process) {
            painter.drawRoundedRect(r, 6, 6);
        } else {
            QPolygonF dia;
            dia << QPointF(r.center().x(), r.top()) << QPointF(r.right(), r.center().y()) << QPointF(r.center().x(), r.bottom())
                << QPointF(r.left(), r.center().y());
            painter.drawPolygon(dia);
        }
        painter.setPen(pal.text);
        QFont nf = f;
        nf.setPixelSize(n.kind == FlowNode::Decision ? 12 : 13);
        painter.setFont(nf);
        const qreal inset = n.kind == FlowNode::Decision ? 30 : 8;
        painter.drawText(r.adjusted(inset, 2, -inset, -2), Qt::AlignCenter | Qt::TextWordWrap, n.text);
    }
    painter.restore();
}

QImage renderFlowchart(const FlowchartDef& def, const Palette& pal, int pixelWidth) {
    const QSizeF design = def.designSize();
    const qreal scale = pixelWidth / design.width();
    QImage img(QSize(pixelWidth, static_cast<int>(design.height() * scale) + 20), QImage::Format_ARGB32_Premultiplied);
    img.fill(pal.surface);
    QPainter p(&img);
    paintFlowchart(p, def, QRectF(0, 0, img.width(), img.height()), pal);
    return img;
}

FlowchartWidget::FlowchartWidget(QWidget* parent) : QWidget(parent) {
    QSizePolicy sp(QSizePolicy::Expanding, QSizePolicy::Preferred);
    sp.setHeightForWidth(true);
    setSizePolicy(sp);
}

void FlowchartWidget::setDefinition(const FlowchartDef& def) {
    def_ = def;
    updateGeometry();
    update();
}

QSize FlowchartWidget::sizeHint() const {
    const QSizeF d = def_.designSize();
    return QSize(static_cast<int>(d.width() * 0.8), static_cast<int>(d.height() * 0.8));
}

int FlowchartWidget::heightForWidth(int w) const {
    const QSizeF d = def_.designSize();
    return static_cast<int>(w * d.height() / d.width()) + 20;
}

void FlowchartWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    if (def_.nodes.isEmpty()) return;
    paintFlowchart(p, def_, QRectF(rect()), currentPalette());
}

}  // namespace gui
