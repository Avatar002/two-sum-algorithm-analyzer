#pragma once
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QProgressBar>
#include <QSpinBox>
#include <QWidget>

#include "AppController.h"
#include "BenchmarkTable.h"
#include "ChartPanel.h"

namespace gui {

class BenchmarkPage : public QWidget {
    Q_OBJECT
public:
    explicit BenchmarkPage(AppController* controller, QWidget* parent = nullptr);

public slots:
    void loadDefaults();     // controls <- saved settings
    void startBenchmark();   // controls -> config -> worker thread
    void startWithDefaults();
    void cancelBenchmark();
    void refreshTheme();

private:
    void setRunning(bool running);
    void setStatus(const QString& text, const char* role = "muted");
    bool readConfig(twosum::BenchmarkConfig* cfg, QString* error);

    AppController* controller_;
    QLineEdit* sizes_;
    QSpinBox* reps_;
    QSpinBox* seed_;
    QComboBox* placement_;
    QCheckBox* warmup_;
    QPushButton *startBtn_, *cancelBtn_;
    QProgressBar* progress_;
    QLabel *status_, *error_, *footnote_;
    BenchmarkTable* table_;
    ChartPanel* chart_;
    twosum::BenchmarkResult live_;
    QList<QWidget*> inputs_;
};

}  // namespace gui
