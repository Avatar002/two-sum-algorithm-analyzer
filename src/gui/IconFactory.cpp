#include "IconFactory.h"

#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace gui {
namespace {

// All icons are designed on a 24 x 24 grid with a 1.7 px round stroke.
void draw(QPainter& p, Icon icon, const QColor& color) {
    QPen pen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    auto line = [&](qreal x1, qreal y1, qreal x2, qreal y2) { p.drawLine(QPointF(x1, y1), QPointF(x2, y2)); };
    auto poly = [&](std::initializer_list<QPointF> pts) {
        QPainterPath path;
        bool first = true;
        for (const QPointF& pt : pts) { if (first) path.moveTo(pt); else path.lineTo(pt); first = false; }
        p.drawPath(path);
    };

    switch (icon) {
        case Icon::Overview:
            for (QPointF o : {QPointF(4, 4), QPointF(13.5, 4), QPointF(4, 13.5), QPointF(13.5, 13.5)})
                p.drawRoundedRect(QRectF(o.x(), o.y(), 6.5, 6.5), 1.6, 1.6);
            break;
        case Icon::Solver:
            poly({{8.5, 4}, {5, 4}, {5, 20}, {8.5, 20}});
            poly({{15.5, 4}, {19, 4}, {19, 20}, {15.5, 20}});
            line(12, 9, 12, 15);
            line(9, 12, 15, 12);
            break;
        case Icon::Comparison:
            line(3.5, 20.5, 20.5, 20.5);
            p.drawRoundedRect(QRectF(5.5, 11, 4.5, 9.5), 1, 1);
            p.drawRoundedRect(QRectF(14, 4.5, 4.5, 16), 1, 1);
            break;
        case Icon::Benchmark:
            p.drawEllipse(QPointF(12, 13.5), 7.5, 7.5);
            line(12, 13.5, 15.5, 10);
            line(9.5, 3, 14.5, 3);
            line(12, 3, 12, 6);
            break;
        case Icon::Tests:
            p.drawRoundedRect(QRectF(4, 4, 16, 16), 3.5, 3.5);
            poly({{8.2, 12.3}, {11, 15.2}, {16, 9.2}});
            break;
        case Icon::Reports:
            poly({{7, 3}, {14, 3}, {19, 8}, {19, 21}, {7, 21}, {7, 3}});
            poly({{14, 3}, {14, 8}, {19, 8}});
            line(10, 13, 16, 13);
            line(10, 17, 16, 17);
            break;
        case Icon::Settings:
            line(4, 7, 20, 7);
            line(4, 12, 20, 12);
            line(4, 17, 20, 17);
            p.setBrush(color);
            p.drawEllipse(QPointF(9, 7), 2.3, 2.3);
            p.drawEllipse(QPointF(15.5, 12), 2.3, 2.3);
            p.drawEllipse(QPointF(8, 17), 2.3, 2.3);
            break;
        case Icon::Play:
            p.setBrush(color);
            poly({{8, 5.5}, {19, 12}, {8, 18.5}, {8, 5.5}});
            break;
        case Icon::Stop:
            p.setBrush(color);
            p.drawRoundedRect(QRectF(6.5, 6.5, 11, 11), 2, 2);
            break;
        case Icon::Download:
            line(12, 4, 12, 15);
            poly({{7, 10.5}, {12, 15.5}, {17, 10.5}});
            line(5, 19.5, 19, 19.5);
            break;
        case Icon::Document:
            poly({{7, 3}, {14, 3}, {19, 8}, {19, 21}, {7, 21}, {7, 3}});
            poly({{14, 3}, {14, 8}, {19, 8}});
            break;
        case Icon::Clear:
            line(6.5, 6.5, 17.5, 17.5);
            line(17.5, 6.5, 6.5, 17.5);
            break;
        case Icon::Refresh: {
            QPainterPath arc;
            arc.arcMoveTo(QRectF(5, 5, 14, 14), 40);
            arc.arcTo(QRectF(5, 5, 14, 14), 40, 280);
            p.drawPath(arc);
            poly({{14.5, 4.5}, {16.2, 7.6}, {12.8, 8.2}});
            break;
        }
        case Icon::Check:
            poly({{5, 12.5}, {10, 17.5}, {19, 7}});
            break;
    }
}

}  // namespace

QPixmap iconPixmap(Icon icon, const QColor& color, int size) {
    const qreal dpr = 2.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(size / 24.0, size / 24.0);
    draw(p, icon, color);
    return pm;
}

QIcon makeIcon(Icon icon, const QColor& off, const QColor& on, int size) {
    QIcon ic;
    const QPixmap offPm = iconPixmap(icon, off, size);
    const QPixmap onPm = iconPixmap(icon, on, size);
    ic.addPixmap(offPm, QIcon::Normal, QIcon::Off);
    ic.addPixmap(offPm, QIcon::Active, QIcon::Off);
    ic.addPixmap(onPm, QIcon::Normal, QIcon::On);
    ic.addPixmap(onPm, QIcon::Active, QIcon::On);
    return ic;
}

QIcon makeIcon(Icon icon, const QColor& color, int size) { return makeIcon(icon, color, color, size); }

}  // namespace gui
