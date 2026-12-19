#include "MainWindow.h"

#include <QApplication>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "BenchmarkPage.h"
#include "ComparisonPage.h"
#include "IconFactory.h"
#include "OverviewPage.h"
#include "ReportsPage.h"
#include "SettingsPage.h"
#include "SolverPage.h"
#include "TestCasesPage.h"
#include "Theme.h"
#include "UiHelpers.h"
#include "benchmark/Benchmark.h"

namespace gui {
namespace {
struct NavItem { const char* text; Icon icon; };
const NavItem kNav[] = {
    {"Overview", Icon::Overview},       {"Two Sum Solver", Icon::Solver}, {"Algorithm Comparison", Icon::Comparison},
    {"Benchmark Lab", Icon::Benchmark}, {"Test Cases", Icon::Tests},      {"Reports", Icon::Reports},
    {"Settings", Icon::Settings},
};
}  // namespace

MainWindow::MainWindow(AppController* controller, QWidget* parent)
    : QMainWindow(parent), controller_(controller), appliedTheme_(controller->settings().theme) {
    setWindowTitle("Two Sum Algorithm Analyzer");
    setWindowIcon(QIcon(":/icons/app.png"));
    resize(1320, 840);
    setMinimumSize(1120, 700);

    auto* central = new QWidget;
    central->setObjectName("Root");
    auto* h = new QHBoxLayout(central);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(0);
    auto* sidebar = new QFrame;
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(236);
    buildSidebar(sidebar);
    h->addWidget(sidebar);

    stack_ = new QStackedWidget;
    overview_ = new OverviewPage(controller_);
    solver_ = new SolverPage(controller_);
    comparison_ = new ComparisonPage(controller_);
    benchmark_ = new BenchmarkPage(controller_);
    tests_ = new TestCasesPage(controller_);
    reports_ = new ReportsPage(controller_);
    settings_ = new SettingsPage(controller_);
    for (QWidget* p : std::initializer_list<QWidget*>{overview_, solver_, comparison_, benchmark_, tests_, reports_, settings_}) stack_->addWidget(p);
    h->addWidget(stack_, 1);
    setCentralWidget(central);

    connect(overview_, &OverviewPage::navigateRequested, this, &MainWindow::navigateTo);
    connect(overview_, &OverviewPage::runTestsRequested, this, [this] { navigateTo(PageId::Tests); controller_->runTests(); });
    connect(overview_, &OverviewPage::runBenchmarkRequested, this, [this] { navigateTo(PageId::Benchmark); benchmark_->startWithDefaults(); });

    connect(controller_, &AppController::benchmarkStarted, this, [this] { runningLabel_->setText("\u25CF Benchmark running"); });
    connect(controller_, &AppController::benchmarkFinished, this, [this] { runningLabel_->setText(""); });
    connect(controller_, &AppController::settingsChanged, this, &MainWindow::applyThemeFromSettings);

    navigateTo(PageId::Overview);
}

void MainWindow::buildSidebar(QWidget* sidebar) {
    auto* v = new QVBoxLayout(sidebar);
    v->setContentsMargins(0, 22, 0, 16);
    v->setSpacing(2);

    auto* brand = new QHBoxLayout;
    brand->setContentsMargins(20, 0, 16, 0);
    brand->setSpacing(10);
    auto* logo = new QLabel;
    logo->setPixmap(QPixmap(":/icons/app.png").scaled(34, 34, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    brand->addWidget(logo);
    auto* titles = new QVBoxLayout;
    titles->setSpacing(0);
    auto* t = new QLabel("Two Sum");
    t->setObjectName("BrandTitle");
    auto* s = new QLabel("Algorithm Analyzer");
    s->setObjectName("BrandSub");
    titles->addWidget(t);
    titles->addWidget(s);
    brand->addLayout(titles);
    brand->addStretch(1);
    v->addLayout(brand);
    v->addSpacing(22);

    auto* group = new QButtonGroup(this);
    group->setExclusive(true);
    for (int i = 0; i < 7; ++i) {
        auto* b = new QPushButton(kNav[i].text);
        b->setObjectName("NavButton");
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setIconSize(QSize(18, 18));
        b->setProperty("pageIndex", i);
        group->addButton(b, i);
        nav_ << b;
        v->addWidget(b);
    }
    connect(group, &QButtonGroup::idClicked, this, [this](int id) { navigateTo(static_cast<PageId>(id)); });
    updateNavIcons();

    v->addStretch(1);
    runningLabel_ = new QLabel;
    runningLabel_->setObjectName("SidebarFooter");
    runningLabel_->setContentsMargins(20, 0, 0, 0);
    runningLabel_->setStyleSheet("color: " + currentPalette().accent.name() + ";");
    v->addWidget(runningLabel_);
    auto* footer = new QLabel(QString("v1.0.0  \u00B7  %1  \u00B7  C++17 / Qt %2")
                                  .arg(QString::fromStdString(twosum::buildTypeDescription()).section(' ', 0, 0), qVersion()));
    footer->setObjectName("SidebarFooter");
    footer->setContentsMargins(20, 6, 0, 0);
    v->addWidget(footer);
}

void MainWindow::updateNavIcons() {
    const Palette& p = currentPalette();
    for (int i = 0; i < nav_.size(); ++i) nav_[i]->setIcon(makeIcon(kNav[i].icon, p.textMuted, p.text, 18));
    if (runningLabel_) runningLabel_->setStyleSheet("color: " + p.accent.name() + ";");
}

void MainWindow::applyThemeFromSettings() {
    const ThemeMode mode = controller_->settings().theme;
    if (mode == appliedTheme_) return;
    appliedTheme_ = mode;
    applyTheme(mode);
    updateNavIcons();
    overview_->refreshTheme();
    comparison_->refreshTheme();
    benchmark_->refreshTheme();
    reports_->refreshTheme();
    tests_->refresh();
    solver_->update();
}

void MainWindow::navigateTo(PageId page) {
    const int i = static_cast<int>(page);
    stack_->setCurrentIndex(i);
    nav_[i]->setChecked(true);
}

PageId MainWindow::currentPage() const { return static_cast<PageId>(stack_->currentIndex()); }

void MainWindow::closeEvent(QCloseEvent* e) {
    if (controller_->isBenchmarkRunning()) {
        const auto answer = QMessageBox::question(this, "Benchmark running",
                                                  "A benchmark is still running. Cancel it and exit?");
        if (answer != QMessageBox::Yes) { e->ignore(); return; }
        controller_->cancelBenchmark();
    }
    e->accept();
}

}  // namespace gui
