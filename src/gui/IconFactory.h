#pragma once
// Line icons drawn with QPainter: one consistent style, tinted to the current theme.

#include <QColor>
#include <QIcon>

namespace gui {

enum class Icon {
    Overview, Solver, Comparison, Benchmark, Tests, Reports, Settings,
    Play, Stop, Download, Document, Clear, Refresh, Check
};

QPixmap iconPixmap(Icon icon, const QColor& color, int size = 20);
// Icon with a muted "off" state and a bright "on" state (for checkable navigation buttons).
QIcon makeIcon(Icon icon, const QColor& off, const QColor& on, int size = 20);
QIcon makeIcon(Icon icon, const QColor& color, int size = 20);

}  // namespace gui
