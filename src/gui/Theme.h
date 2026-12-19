#pragma once
// Colour palettes (dark / light), application style sheet and fonts.

#include <QColor>
#include <QFont>
#include <QString>

namespace gui {

enum class ThemeMode { Dark, Light };

struct Palette {
    ThemeMode mode = ThemeMode::Dark;
    QColor bg, sidebar, surface, surfaceAlt, input, hover, navActive, border, borderStrong;
    QColor text, textMuted, textDisabled;
    QColor accent, accentHover, onAccent;
    QColor brute, hash;  // series colours: Brute Force (amber) and Hash Map (teal), used everywhere
    QColor success, danger, warning;
};

Palette paletteFor(ThemeMode mode);
const Palette& currentPalette();

// Applies the Fusion style, palette, fonts and style sheet to the running QApplication.
void applyTheme(ThemeMode mode);

QString buildStyleSheet(const Palette& p);
QFont uiFont(int pixelSize = 13);
QFont monospaceFont(int pixelSize = 13);
QString rgbaString(const QColor& c, int alpha);

}  // namespace gui
