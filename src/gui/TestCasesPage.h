#pragma once
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QTableWidget>
#include <QWidget>

#include "AppController.h"

namespace gui {

class TestCasesPage : public QWidget {
    Q_OBJECT
public:
    explicit TestCasesPage(AppController* controller, QWidget* parent = nullptr);

public slots:
    void runTests();
    void refresh();

private:
    AppController* controller_;
    QComboBox* filter_;
    QTableWidget* table_;
    QWidget* summaryRow_;
    QWidget* empty_;
    QLabel *total_, *passed_, *failed_, *percent_, *status_;
};

}  // namespace gui
