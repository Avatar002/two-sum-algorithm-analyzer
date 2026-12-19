#pragma once
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QWidget>

#include "AppController.h"
#include "FlowchartWidget.h"

class QVBoxLayout;

namespace gui {

class ComparisonPage : public QWidget {
    Q_OBJECT
public:
    explicit ComparisonPage(AppController* controller, QWidget* parent = nullptr);
    void refreshTheme();

private:
    void rebuildMeasured();
    AppController* controller_;
    FlowchartWidget *flowBf_, *flowHm_;
    QVBoxLayout* measuredLayout_;
    QWidget* measuredHost_ = nullptr;
};

}  // namespace gui
