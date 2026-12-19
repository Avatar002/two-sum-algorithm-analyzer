#pragma once
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QWidget>

#include "AppController.h"

namespace gui {

class SettingsPage : public QWidget {
    Q_OBJECT
public:
    explicit SettingsPage(AppController* controller, QWidget* parent = nullptr);

private:
    void load();
    void apply();   // controls -> controller (saved immediately)
    AppController* controller_;
    bool loading_ = false;
    QComboBox *theme_, *placement_, *delimiter_, *unit_;
    QSpinBox *reps_, *decimals_, *randomTests_, *seed_, *testSeed_;
    QLineEdit* sizes_;
    QCheckBox *warmup_, *bom_;
    QLabel* sizesError_;
};

}  // namespace gui
