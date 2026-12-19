#pragma once
// Small helpers that keep the page code short and the look consistent.

#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

namespace gui::ui {

QLabel* label(const QString& text, const char* role = nullptr, QWidget* parent = nullptr);
QFrame* card(QWidget* parent = nullptr);   // bordered surface
QFrame* tile(QWidget* parent = nullptr);   // smaller inset surface
QFrame* divider(QWidget* parent = nullptr);
QPushButton* button(const QString& text, const QIcon& icon = QIcon(), bool accent = false, QWidget* parent = nullptr);

// Re-evaluates the style sheet after a dynamic property changed.
void repolish(QWidget* w);

enum class Chip { Pass, Fail, Neutral, Warn };
void setChip(QLabel* chip, const QString& text, Chip kind);
void setRole(QLabel* l, const char* role);

// Standard page scaffold: title + subtitle header and a body. When `scroll` is true the body
// lives inside a vertical scroll area, otherwise it simply fills the page.
struct Page {
    QWidget* root = nullptr;
    QVBoxLayout* body = nullptr;
    QHBoxLayout* headerActions = nullptr;  // right side of the header row (buttons)
};
Page makePage(const QString& title, const QString& subtitle, bool scroll = true);

// Card with an optional heading. Returns the card; its content goes into the returned layout.
QFrame* titledCard(const QString& title, QVBoxLayout** contentLayout, const QString& caption = QString());

// Centered message with an optional action button, shown when there is nothing real to display.
class EmptyState : public QFrame {
    Q_OBJECT
public:
    EmptyState(const QString& message, const QString& actionText = QString(), QWidget* parent = nullptr);
    QPushButton* actionButton() const { return action_; }
    void setMessage(const QString& m) { message_->setText(m); }
private:
    QLabel* message_;
    QPushButton* action_ = nullptr;
};

QString formatInt(long long v);  // 12,345

}  // namespace gui::ui
