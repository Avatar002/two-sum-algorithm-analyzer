#include "Theme.h"

#include <QApplication>
#include <QFile>
#include <QPalette>
#include <QStyleFactory>

namespace gui {
namespace {
Palette g_current = paletteFor(ThemeMode::Dark);
}

Palette paletteFor(ThemeMode mode) {
    Palette p;
    p.mode = mode;
    if (mode == ThemeMode::Dark) {
        p.bg = "#14161a";          p.sidebar = "#101215";   p.surface = "#1a1d22";   p.surfaceAlt = "#21252b";
        p.input = "#16191d";       p.hover = "#262b32";     p.navActive = "#2a3038"; p.border = "#2a2f37";
        p.borderStrong = "#3b414c"; p.text = "#e6e9ee";     p.textMuted = "#98a1ae"; p.textDisabled = "#5d6571";
        p.accent = "#45b7a8";      p.accentHover = "#5cc7b9"; p.onAccent = "#0b1412";
        p.brute = "#e5a64b";       p.hash = "#45b7a8";
        p.success = "#52bd83";     p.danger = "#ea6f64";    p.warning = "#e5a64b";
    } else {
        p.bg = "#f2f3f5";          p.sidebar = "#e9ebef";   p.surface = "#ffffff";   p.surfaceAlt = "#f4f5f7";
        p.input = "#ffffff";       p.hover = "#e6e9ee";     p.navActive = "#dce2ea"; p.border = "#dcdfe5";
        p.borderStrong = "#c3c8d0"; p.text = "#1b2027";     p.textMuted = "#5f6b7a"; p.textDisabled = "#9aa3af";
        p.accent = "#0f7f73";      p.accentHover = "#0c6a60"; p.onAccent = "#ffffff";
        p.brute = "#b8730b";       p.hash = "#0f7f73";
        p.success = "#1a7f4b";     p.danger = "#c23b2e";    p.warning = "#a86a08";
    }
    return p;
}

const Palette& currentPalette() { return g_current; }

QString rgbaString(const QColor& c, int alpha) {
    return QString("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(alpha);
}

QFont uiFont(int pixelSize) {
    QFont f;
    f.setFamilies({"Segoe UI Variable Text", "Segoe UI", "Inter", "Helvetica Neue", "Noto Sans", "Arial"});
    f.setPixelSize(pixelSize);
    return f;
}

QFont monospaceFont(int pixelSize) {
    QFont f;
    f.setFamilies({"Cascadia Mono", "Consolas", "JetBrains Mono", "DejaVu Sans Mono", "Menlo", "Courier New"});
    f.setStyleHint(QFont::Monospace);
    f.setPixelSize(pixelSize);
    return f;
}

QString buildStyleSheet(const Palette& p) {
    QFile file(":/styles/app.qss");
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    QString qss = QString::fromUtf8(file.readAll());

    const bool dark = p.mode == ThemeMode::Dark;
    const QString suffix = dark ? "dark" : "light";
    const QString tone = dark ? "darktheme" : "lighttheme";
    const QList<QPair<QString, QString>> tokens = {
        {"bg", p.bg.name()},
        {"sidebar", p.sidebar.name()},
        {"surfaceAlt", p.surfaceAlt.name()},
        {"surface", p.surface.name()},
        {"input", p.input.name()},
        {"hover", p.hover.name()},
        {"navActive", p.navActive.name()},
        {"borderStrong", p.borderStrong.name()},
        {"border", p.border.name()},
        {"textMuted", p.textMuted.name()},
        {"textDisabled", p.textDisabled.name()},
        {"text", p.text.name()},
        {"accentHover", p.accentHover.name()},
        {"accent", p.accent.name()},
        {"onAccent", p.onAccent.name()},
        {"brute", p.brute.name()},
        {"hash", p.hash.name()},
        {"successBg", rgbaString(p.success, 40)},
        {"dangerBg", rgbaString(p.danger, 40)},
        {"warningBg", rgbaString(p.warning, 40)},
        {"success", p.success.name()},
        {"danger", p.danger.name()},
        {"warning", p.warning.name()},
        {"chevDown", QString(":/icons/chevron-down-%1.png").arg(suffix)},
        {"chevUp", QString(":/icons/chevron-up-%1.png").arg(suffix)},
        {"check", QString(":/icons/check-%1.png").arg(tone)},
        {"dot", QString(":/icons/dot-%1.png").arg(tone)},
    };
    for (const auto& t : tokens) qss.replace("@" + t.first + "@", t.second);
    return qss;
}

void applyTheme(ThemeMode mode) {
    g_current = paletteFor(mode);
    const Palette& p = g_current;
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    QPalette pal;
    pal.setColor(QPalette::Window, p.bg);
    pal.setColor(QPalette::WindowText, p.text);
    pal.setColor(QPalette::Base, p.input);
    pal.setColor(QPalette::AlternateBase, p.surfaceAlt);
    pal.setColor(QPalette::Text, p.text);
    pal.setColor(QPalette::Button, p.surfaceAlt);
    pal.setColor(QPalette::ButtonText, p.text);
    pal.setColor(QPalette::Highlight, p.accent);
    pal.setColor(QPalette::HighlightedText, p.onAccent);
    pal.setColor(QPalette::ToolTipBase, p.surface);
    pal.setColor(QPalette::ToolTipText, p.text);
    pal.setColor(QPalette::PlaceholderText, p.textDisabled);
    pal.setColor(QPalette::Disabled, QPalette::Text, p.textDisabled);
    pal.setColor(QPalette::Disabled, QPalette::ButtonText, p.textDisabled);
    qApp->setPalette(pal);
    qApp->setFont(uiFont(13));
    qApp->setStyleSheet(buildStyleSheet(p));
}

}  // namespace gui
