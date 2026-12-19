#include "OverviewPage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "IconFactory.h"
#include "UiHelpers.h"

namespace gui {
namespace {

QFrame* algorithmCard(const QString& name, const QString& role, const QString& blurb, const QString& time, const QString& timeNote,
                      const QString& space, const QString& spaceNote) {
    QFrame* card = ui::card();
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(12);
    auto* head = new QHBoxLayout;
    auto* stripe = new QFrame;
    stripe->setProperty("stripe", role);
    stripe->setFixedSize(4, 22);
    head->addWidget(stripe);
    head->addWidget(ui::label(name, "h2"));
    head->addStretch(1);
    v->addLayout(head);
    auto* b = ui::label(blurb, "muted");
    b->setWordWrap(true);
    v->addWidget(b);
    auto* tiles = new QHBoxLayout;
    tiles->setSpacing(10);
    auto addTile = [&](const QString& cap, const QString& value, const QString& note) {
        auto* t = ui::tile();
        auto* tl = new QVBoxLayout(t);
        tl->setContentsMargins(14, 10, 14, 12);
        tl->setSpacing(2);
        tl->addWidget(ui::label(cap, "caption"));
        auto* val = ui::label(value, "stat");
        val->setProperty("role", "stat");
        tl->addWidget(val);
        tl->addWidget(ui::label(note, "muted"));
        tiles->addWidget(t, 1);
    };
    addTile("TIME COMPLEXITY", time, timeNote);
    addTile("SPACE COMPLEXITY", space, spaceNote);
    v->addLayout(tiles);
    return card;
}

}  // namespace

OverviewPage::OverviewPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Two Sum Algorithm Analyzer",
                             "Find two numbers that add up to a target, with a brute-force O(n\u00B2) search and a one-pass hash map O(n), "
                             "then compare theory with measured execution time.");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    // quick actions
    auto* actions = new QHBoxLayout;
    actions->setSpacing(10);
    const Palette& pal = currentPalette();
    auto addAction = [&](const QString& text, Icon icon, bool accent, auto handler, const char* name) {
        auto* b = ui::button(text, makeIcon(icon, accent ? pal.onAccent : pal.textMuted), accent);
        b->setObjectName(name);
        connect(b, &QPushButton::clicked, this, handler);
        actions->addWidget(b);
    };
    addAction("Run Benchmark", Icon::Play, true, [this] { emit runBenchmarkRequested(); }, "qaBenchmark");
    addAction("Run All Tests", Icon::Tests, false, [this] { emit runTestsRequested(); }, "qaTests");
    addAction("Open Solver", Icon::Solver, false, [this] { emit navigateRequested(PageId::Solver); }, "qaSolver");
    addAction("Reports and Export", Icon::Reports, false, [this] { emit navigateRequested(PageId::Reports); }, "qaReports");
    actions->addStretch(1);
    page.body->addLayout(actions);

    // algorithm cards
    auto* cards = new QHBoxLayout;
    cards->setSpacing(18);
    cards->addWidget(algorithmCard("Brute Force", "bruteforce", "Checks every pair of elements with two nested loops. Simple, needs no extra memory, but the work grows with the square of the input.",
                                   "O(n\u00B2)", "n(n-1)/2 pair checks in the worst case", "O(1)", "no auxiliary memory"));
    cards->addWidget(algorithmCard("Hash Map", "hashmap", "Scans the array once and remembers every value seen so far in a hash map, so the complement of each element is found with one lookup.",
                                   "O(n)", "average case, one pass", "O(n)", "one map entry per element"));
    page.body->addLayout(cards);

    // latest benchmark + tests
    auto* row = new QHBoxLayout;
    row->setSpacing(18);
    QVBoxLayout* bl = nullptr;
    QFrame* benchCard = ui::titledCard("Latest benchmark", &bl, "Average of the recorded trials per dataset size.");
    table_ = new BenchmarkTable(BenchmarkTable::Mode::Summary);
    table_->setObjectName("overviewTable");
    table_->setMinimumHeight(170);
    auto* be = new ui::EmptyState("No benchmark has been run yet.", "Open Benchmark Lab");
    benchEmpty_ = be;
    connect(be->actionButton(), &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Benchmark); });
    bl->addWidget(be);
    bl->addWidget(table_);
    row->addWidget(benchCard, 3);

    QVBoxLayout* tl = nullptr;
    QFrame* testCard = ui::titledCard("Testing summary", &tl, "Correctness tests for both algorithms.");
    auto* te = new ui::EmptyState("The tests have not been run yet.", "Run All Tests");
    testsEmpty_ = te;
    connect(te->actionButton(), &QPushButton::clicked, this, [this] { emit runTestsRequested(); });
    tl->addWidget(te);
    testsBody_ = new QWidget;
    auto* grid = new QGridLayout(testsBody_);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    auto stat = [&](int r, const QString& cap, QLabel** out, const char* name) {
        grid->addWidget(ui::label(cap, "muted"), r, 0);
        *out = ui::label("-", "h2");
        (*out)->setObjectName(name);
        grid->addWidget(*out, r, 1, Qt::AlignRight);
    };
    stat(0, "Total tests", &total_, "ovTotal");
    stat(1, "Passed", &passed_, "ovPassed");
    stat(2, "Failed", &failed_, "ovFailed");
    stat(3, "Pass percentage", &percent_, "ovPercent");
    grid->addWidget(ui::label("Overall status", "muted"), 4, 0);
    status_ = new QLabel;
    status_->setObjectName("ovStatus");
    grid->addWidget(status_, 4, 1, Qt::AlignRight);
    tl->addWidget(testsBody_);
    tl->addStretch(1);
    row->addWidget(testCard, 2);
    page.body->addLayout(row);

    chart_ = new ChartPanel(ChartKind::AverageComparison);
    chart_->setMinimumHeight(360);
    page.body->addWidget(chart_);
    page.body->addStretch(1);

    connect(controller_, &AppController::benchmarkUpdated, this, &OverviewPage::refresh);
    connect(controller_, &AppController::testsUpdated, this, &OverviewPage::refresh);
    refresh();
}

void OverviewPage::refreshTheme() { refresh(); }

void OverviewPage::refresh() {
    const auto& b = controller_->benchmark();
    benchEmpty_->setVisible(!b);
    table_->setVisible(b.has_value());
    if (b) table_->setResult(*b);
    chart_->setResult(b ? &*b : nullptr);

    const auto& t = controller_->tests();
    testsEmpty_->setVisible(!t);
    testsBody_->setVisible(t.has_value());
    if (t) {
        total_->setText(QString::number(t->total));
        passed_->setText(QString::number(t->passed));
        failed_->setText(QString::number(t->failed));
        percent_->setText(QString::number(t->passPercent, 'f', 1) + " %");
        ui::setChip(status_, QString::fromStdString(t->overallStatus()), t->allPassed() ? ui::Chip::Pass : ui::Chip::Fail);
    }
}

}  // namespace gui
