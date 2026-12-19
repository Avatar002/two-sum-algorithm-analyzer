#include "TestCasesPage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QVBoxLayout>

#include "IconFactory.h"
#include "Theme.h"
#include "UiHelpers.h"

namespace gui {
namespace {

QString describeResult(const twosum::TwoSumResult& r) {
    if (!r.found) return "No Solution Found";
    return QString("(%1, %2): %3 + %4").arg(r.firstIndex).arg(r.secondIndex).arg(r.firstValue).arg(r.secondValue);
}

QTableWidgetItem* item(const QString& text, const QString& tip = QString()) {
    auto* it = new QTableWidgetItem(text);
    it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    it->setToolTip(tip.isEmpty() ? text : tip);
    return it;
}

}  // namespace

TestCasesPage::TestCasesPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Test Cases",
                             "Every case runs through both algorithms. A test passes when existence is correct, the indices are valid and "
                             "different, the values sum to the target, and both algorithms agree.", false);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    auto* runBtn = ui::button("Run All Tests", makeIcon(Icon::Play, currentPalette().onAccent), true);
    runBtn->setObjectName("runTests");
    page.headerActions->addWidget(runBtn);
    connect(runBtn, &QPushButton::clicked, this, &TestCasesPage::runTests);

    // summary tiles
    summaryRow_ = new QWidget;
    auto* sr = new QHBoxLayout(summaryRow_);
    sr->setContentsMargins(0, 0, 0, 0);
    sr->setSpacing(12);
    auto makeStat = [&](const QString& caption, QLabel** valueOut, const char* objName) {
        auto* t = ui::card();
        auto* l = new QVBoxLayout(t);
        l->setContentsMargins(16, 10, 16, 12);
        l->setSpacing(2);
        l->addWidget(ui::label(caption.toUpper(), "caption"));
        *valueOut = ui::label("-", "stat");
        (*valueOut)->setObjectName(objName);
        l->addWidget(*valueOut);
        sr->addWidget(t, 1);
    };
    makeStat("Total tests", &total_, "statTotal");
    makeStat("Passed", &passed_, "statPassed");
    makeStat("Failed", &failed_, "statFailed");
    makeStat("Pass percentage", &percent_, "statPercent");
    auto* statusCard = ui::card();
    auto* sl = new QVBoxLayout(statusCard);
    sl->setContentsMargins(16, 10, 16, 12);
    sl->addWidget(ui::label("OVERALL STATUS", "caption"));
    status_ = new QLabel;
    status_->setObjectName("statStatus");
    ui::setChip(status_, "NOT RUN", ui::Chip::Neutral);
    sl->addWidget(status_, 0, Qt::AlignLeft);
    sl->addStretch(1);
    sr->addWidget(statusCard, 1);
    page.body->addWidget(summaryRow_);

    auto* filterRow = new QHBoxLayout;
    filterRow->addWidget(ui::label("Show", "muted"));
    filter_ = new QComboBox;
    filter_->addItems({"All tests", "Predefined edge cases", "Random tests", "Failed only"});
    filterRow->addWidget(filter_);
    filterRow->addStretch(1);
    page.body->addLayout(filterRow);

    empty_ = new ui::EmptyState("No tests have been run yet.\nPress \"Run All Tests\" to execute the predefined edge cases and the seeded random cases.");
    page.body->addWidget(empty_);

    table_ = new QTableWidget;
    table_->setObjectName("testTable");
    table_->setColumnCount(8);
    table_->setHorizontalHeaderLabels({"#", "Test", "Array", "Target", "Expected", "Brute Force result", "Hash Map result", "Status"});
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setFocusPolicy(Qt::NoFocus);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table_->horizontalHeader()->setStretchLastSection(false);
    const int widths[] = {44, 250, 170, 90, 110, 150, 150, 64};
    for (int i = 0; i < 8; ++i) table_->setColumnWidth(i, widths[i]);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    table_->hide();
    page.body->addWidget(table_, 1);

    connect(filter_, &QComboBox::currentIndexChanged, this, &TestCasesPage::refresh);
    connect(controller_, &AppController::testsUpdated, this, &TestCasesPage::refresh);
    refresh();
}

void TestCasesPage::runTests() { controller_->runTests(); }

void TestCasesPage::refresh() {
    const auto& tests = controller_->tests();
    const Palette& pal = currentPalette();
    if (!tests) {
        empty_->show();
        table_->hide();
        return;
    }
    empty_->hide();
    table_->show();
    total_->setText(QString::number(tests->total));
    passed_->setText(QString::number(tests->passed));
    failed_->setText(QString::number(tests->failed));
    percent_->setText(QString::number(tests->passPercent, 'f', 1) + " %");
    ui::setChip(status_, QString::fromStdString(tests->overallStatus()), tests->allPassed() ? ui::Chip::Pass : ui::Chip::Fail);

    const int mode = filter_->currentIndex();
    table_->setRowCount(0);
    int row = 0, number = 0;
    for (const auto& o : tests->outcomes) {
        ++number;
        if (mode == 1 && o.test.category != "Predefined") continue;
        if (mode == 2 && o.test.category != "Random") continue;
        if (mode == 3 && o.passed) continue;
        table_->insertRow(row);
        const QString arr = QString::fromStdString(twosum::describeArray(o.test.values, 10));
        table_->setItem(row, 0, item(QString::number(number)));
        table_->setItem(row, 1, item(QString::fromStdString(o.test.name)));
        table_->setItem(row, 2, item(arr, QString::fromStdString(twosum::describeArray(o.test.values, 200))));
        table_->setItem(row, 3, item(ui::formatInt(o.test.target)));
        table_->setItem(row, 4, item(o.test.expectedFound ? "Solution exists" : "No solution"));
        auto* bf = item(describeResult(o.bruteForce));
        auto* hm = item(describeResult(o.hashMap));
        bf->setForeground(o.bruteForcePassed ? pal.text : pal.danger);
        hm->setForeground(o.hashMapPassed ? pal.text : pal.danger);
        table_->setItem(row, 5, bf);
        table_->setItem(row, 6, hm);
        auto* st = item(o.passed ? "PASS" : "FAIL", o.passed ? "All checks passed" : QString::fromStdString(o.failureReason));
        st->setForeground(o.passed ? pal.success : pal.danger);
        QFont f = st->font();
        f.setBold(true);
        st->setFont(f);
        table_->setItem(row, 7, st);
        ++row;
    }
}

}  // namespace gui
