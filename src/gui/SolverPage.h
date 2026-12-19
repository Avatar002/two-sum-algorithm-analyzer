#pragma once
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QTabWidget>
#include <QWidget>

#include "AppController.h"
#include "algorithms/TwoSumTrace.h"

class QVBoxLayout;

namespace gui {

class SolverPage : public QWidget {
    Q_OBJECT
public:
    explicit SolverPage(AppController* controller, QWidget* parent = nullptr);
    void setInput(const QString& array, const QString& target);
    int exampleCount() const;

public slots:
    void solve();
    void clearAll();
    void loadExample(int index);

private:
    void clearResults();
    QWidget* buildResultCard(twosum::Algorithm alg, const std::vector<twosum::Value>& nums, twosum::Sum target,
                             const twosum::TwoSumResult& r, double ns);
    void showError(const QString& message);

    AppController* controller_;
    QPlainTextEdit* arrayEdit_;
    QLineEdit* targetEdit_;
    QComboBox* examples_;
    QRadioButton *rbBrute_, *rbHash_, *rbBoth_;
    QLabel* error_;
    QVBoxLayout* results_;
    QWidget* resultsHost_;
    QLabel* placeholder_;
    QCheckBox* showTrace_;
    QTabWidget* traceTabs_;
    QPlainTextEdit *bruteTrace_, *hashTrace_;
};

}  // namespace gui
