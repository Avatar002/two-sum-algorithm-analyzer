#include "ArrayView.h"

#include <QFontMetrics>
#include <QPainter>

#include "Theme.h"

namespace gui {

ArrayView::ArrayView(QWidget* parent) : QWidget(parent) {
    setFont(monospaceFont(13));
    recomputeLayout();
}

void ArrayView::setValues(const std::vector<twosum::Value>& values) {
    values_ = values;
    marks_.clear();
    recomputeLayout();
}

void ArrayView::setMarks(const QVector<Mark>& marks) {
    marks_ = marks;
    update();
}

void ArrayView::recomputeLayout() {
    QFontMetrics fm(font());
    int widest = fm.horizontalAdvance("0");
    const std::size_t shown = std::min(values_.size(), kMaxDrawn);
    for (std::size_t i = 0; i < shown; ++i) widest = std::max(widest, fm.horizontalAdvance(QString::number(values_[i])));
    cellWidth_ = std::max(52, widest + 24);
    setMinimumWidth(sizeHint().width());
    updateGeometry();
    update();
}

QSize ArrayView::sizeHint() const {
    const int h = kCellHeight + kIndexHeight + 4;
    if (values_.empty()) return QSize(220, h);
    if (values_.size() > kMaxDrawn) return QSize(520, h);
    return QSize(static_cast<int>(values_.size()) * (cellWidth_ + kGap) - kGap + 2, h);
}

void ArrayView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Palette& pal = currentPalette();

    if (values_.empty()) {
        p.setPen(pal.textMuted);
        p.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft, "[ ]  empty array");
        return;
    }
    if (values_.size() > kMaxDrawn) {
        p.setPen(pal.textMuted);
        p.drawText(rect(), Qt::AlignVCenter | Qt::AlignLeft,
                   QString("Array has %1 values - too many to draw cell by cell.").arg(values_.size()));
        return;
    }

    QFont idxFont = font();
    idxFont.setPixelSize(11);
    for (std::size_t i = 0; i < values_.size(); ++i) {
        const QRectF cell(1 + static_cast<qreal>(i) * (cellWidth_ + kGap), 1, cellWidth_, kCellHeight);
        QColor border = pal.borderStrong;
        QColor fill = pal.surfaceAlt;
        QColor textColor = pal.text;
        int width = 1;
        // Later marks win; if both algorithms picked the same element it shows the last colour.
        for (const Mark& m : marks_) {
            if (m.index == static_cast<int>(i)) {
                border = m.color;
                fill = QColor(m.color.red(), m.color.green(), m.color.blue(), 46);
                width = 2;
            }
        }
        p.setPen(QPen(border, width));
        p.setBrush(fill);
        p.drawRoundedRect(cell, 6, 6);

        p.setFont(font());
        p.setPen(textColor);
        p.drawText(cell, Qt::AlignCenter, QString::number(values_[i]));

        p.setFont(idxFont);
        p.setPen(width == 2 ? border : pal.textMuted);
        p.drawText(QRectF(cell.left(), cell.bottom() + 2, cell.width(), kIndexHeight), Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(i));
    }
}

}  // namespace gui
