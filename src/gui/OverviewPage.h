#pragma once
#include <QLabel>
#include <QPushButton>
#include <QWidget>

#include "AppController.h"
#include "BenchmarkTable.h"
#include "ChartPanel.h"
#include "PageId.h"

namespace gui {

class OverviewPage : public QWidget {
    Q_OBJECT
public:
    explicit OverviewPage(AppController* controller, QWidget* parent = nullptr);
    void refreshTheme();

signals:
    void navigateRequested(PageId page);
    void runBenchmarkRequested();
    void runTestsRequested();

private:
    void refresh();
    AppController* controller_;
    BenchmarkTable* table_;
    QWidget* benchEmpty_;
    QWidget* testsEmpty_;
    QWidget* testsBody_;
    QLabel *total_, *passed_, *failed_, *percent_, *status_;
    ChartPanel* chart_;
};

}  // namespace gui
