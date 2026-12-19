#pragma once
#include <QButtonGroup>
#include <QMainWindow>
#include <QStackedWidget>
#include <QVector>

#include "AppController.h"
#include "PageId.h"

class QPushButton;
class QLabel;

namespace gui {

class OverviewPage;
class SolverPage;
class ComparisonPage;
class BenchmarkPage;
class TestCasesPage;
class ReportsPage;
class SettingsPage;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(AppController* controller, QWidget* parent = nullptr);
    void navigateTo(PageId page);
    PageId currentPage() const;

    OverviewPage* overview() const { return overview_; }
    SolverPage* solver() const { return solver_; }
    ComparisonPage* comparison() const { return comparison_; }
    BenchmarkPage* benchmark() const { return benchmark_; }
    TestCasesPage* tests() const { return tests_; }
    ReportsPage* reports() const { return reports_; }
    SettingsPage* settings() const { return settings_; }

protected:
    void closeEvent(QCloseEvent* e) override;

private:
    void buildSidebar(QWidget* sidebar);
    void updateNavIcons();
    void applyThemeFromSettings();

    AppController* controller_;
    QStackedWidget* stack_;
    QVector<QPushButton*> nav_;
    QLabel* runningLabel_ = nullptr;
    ThemeMode appliedTheme_;
    OverviewPage* overview_;
    SolverPage* solver_;
    ComparisonPage* comparison_;
    BenchmarkPage* benchmark_;
    TestCasesPage* tests_;
    ReportsPage* reports_;
    SettingsPage* settings_;
};

}  // namespace gui
