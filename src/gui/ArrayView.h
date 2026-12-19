#pragma once
// Draws an array as a row of indexed cells; selected elements are highlighted.

#include <QColor>
#include <QVector>
#include <QWidget>

#include "algorithms/TwoSum.h"

namespace gui {

class ArrayView : public QWidget {
    Q_OBJECT
public:
    struct Mark {
        int index;
        QColor color;
    };
    static constexpr std::size_t kMaxDrawn = 400;

    explicit ArrayView(QWidget* parent = nullptr);
    void setValues(const std::vector<twosum::Value>& values);
    void setMarks(const QVector<Mark>& marks);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return QSize(120, sizeHint().height()); }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    void recomputeLayout();
    std::vector<twosum::Value> values_;
    QVector<Mark> marks_;
    int cellWidth_ = 60;
    static constexpr int kCellHeight = 44;
    static constexpr int kGap = 6;
    static constexpr int kIndexHeight = 20;
};

}  // namespace gui
