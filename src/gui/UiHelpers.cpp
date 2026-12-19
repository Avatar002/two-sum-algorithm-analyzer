#include "UiHelpers.h"

#include <QStyle>

#include "data/InputParser.h"

namespace gui::ui {

QLabel* label(const QString& text, const char* role, QWidget* parent) {
    auto* l = new QLabel(text, parent);
    if (role) l->setProperty("role", role);
    return l;
}

QFrame* card(QWidget* parent) {
    auto* f = new QFrame(parent);
    f->setProperty("card", true);
    return f;
}

QFrame* tile(QWidget* parent) {
    auto* f = new QFrame(parent);
    f->setProperty("tile", true);
    return f;
}

QFrame* divider(QWidget* parent) {
    auto* f = new QFrame(parent);
    f->setProperty("divider", true);
    f->setFixedHeight(1);
    return f;
}

QPushButton* button(const QString& text, const QIcon& icon, bool accent, QWidget* parent) {
    auto* b = new QPushButton(text, parent);
    if (!icon.isNull()) { b->setIcon(icon); b->setIconSize(QSize(16, 16)); }
    if (accent) b->setProperty("accent", true);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

void repolish(QWidget* w) {
    w->style()->unpolish(w);
    w->style()->polish(w);
    w->update();
}

void setRole(QLabel* l, const char* role) {
    l->setProperty("role", role);
    repolish(l);
}

void setChip(QLabel* chip, const QString& text, Chip kind) {
    const char* name = kind == Chip::Pass ? "pass" : kind == Chip::Fail ? "fail" : kind == Chip::Warn ? "warn" : "neutral";
    chip->setText(text);
    chip->setProperty("chip", name);
    chip->setAlignment(Qt::AlignCenter);
    repolish(chip);
}

Page makePage(const QString& title, const QString& subtitle, bool scroll) {
    Page p;
    p.root = new QWidget;
    auto* outer = new QVBoxLayout(p.root);
    outer->setContentsMargins(32, 28, 32, 0);
    outer->setSpacing(18);

    auto* header = new QHBoxLayout;
    auto* titles = new QVBoxLayout;
    titles->setSpacing(4);
    titles->addWidget(label(title, "title"));
    auto* sub = label(subtitle, "subtitle");
    sub->setWordWrap(true);
    titles->addWidget(sub);
    header->addLayout(titles, 1);
    p.headerActions = new QHBoxLayout;
    p.headerActions->setSpacing(8);
    header->addLayout(p.headerActions);
    outer->addLayout(header);

    if (scroll) {
        auto* area = new QScrollArea;
        area->setWidgetResizable(true);
        area->setFrameShape(QFrame::NoFrame);
        auto* bodyWidget = new QWidget;
        bodyWidget->setObjectName("PageBody");
        p.body = new QVBoxLayout(bodyWidget);
        p.body->setContentsMargins(0, 0, 8, 28);
        p.body->setSpacing(18);
        area->setWidget(bodyWidget);
        outer->addWidget(area, 1);
    } else {
        p.body = new QVBoxLayout;
        p.body->setContentsMargins(0, 0, 0, 24);
        p.body->setSpacing(16);
        outer->addLayout(p.body, 1);
    }
    return p;
}

QFrame* titledCard(const QString& title, QVBoxLayout** contentLayout, const QString& caption) {
    QFrame* c = card();
    auto* v = new QVBoxLayout(c);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(12);
    auto* head = new QVBoxLayout;
    head->setSpacing(2);
    head->addWidget(label(title, "h2"));
    if (!caption.isEmpty()) {
        auto* cap = label(caption, "muted");
        cap->setWordWrap(true);
        head->addWidget(cap);
    }
    v->addLayout(head);
    *contentLayout = v;
    return c;
}

EmptyState::EmptyState(const QString& message, const QString& actionText, QWidget* parent) : QFrame(parent) {
    setProperty("tile", true);
    auto* v = new QVBoxLayout(this);
    v->setContentsMargins(24, 28, 24, 28);
    v->setSpacing(12);
    v->setAlignment(Qt::AlignCenter);
    message_ = label(message, "muted");
    message_->setAlignment(Qt::AlignCenter);
    message_->setWordWrap(true);
    v->addWidget(message_);
    if (!actionText.isEmpty()) {
        action_ = button(actionText);
        v->addWidget(action_, 0, Qt::AlignCenter);
    }
}

QString formatInt(long long v) { return QString::fromStdString(twosum::formatWithSeparators(v)); }

}  // namespace gui::ui
