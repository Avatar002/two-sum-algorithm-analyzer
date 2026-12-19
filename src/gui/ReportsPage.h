#pragma once
#include <QLabel>
#include <QPushButton>
#include <QWidget>

#include "AppController.h"
#include "BenchmarkTable.h"
#include "ChartPanel.h"

namespace gui {

class ReportsPage : public QWidget {
    Q_OBJECT
public:
    explicit ReportsPage(AppController* controller, QWidget* parent = nullptr);
    void refreshTheme();

    // Dialog-free workers (the buttons call these after asking for a path); they return success.
    bool exportCsvTo(const QString& path);
    bool generateReportInto(const QString& directory);

public slots:
    void exportCsvInteractive();
    void generateReportInteractive();

private:
    void refresh();
    void setMessage(const QString& text, bool error);
    AppController* controller_;
    QWidget* empty_;
    QWidget* summaryHost_;
    QLabel* meta_;
    QLabel* message_;
    BenchmarkTable* table_;
    QList<ChartPanel*> charts_;
};

}  // namespace gui
