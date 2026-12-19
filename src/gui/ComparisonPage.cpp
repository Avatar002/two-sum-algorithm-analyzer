#include "ComparisonPage.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QPlainTextEdit>
#include <QVBoxLayout>

#include "Theme.h"
#include "UiHelpers.h"
#include "algorithms/TwoSumTrace.h"

namespace gui {
namespace {

QFrame* algorithmDetail(const QString& name, const QString& role, const QString& description, const QString& pseudocode,
                        const QStringList& pros, const QStringList& cons) {
    QFrame* card = ui::card();
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(10);
    auto* head = new QHBoxLayout;
    auto* stripe = new QFrame;
    stripe->setProperty("stripe", role);
    stripe->setFixedSize(4, 22);
    head->addWidget(stripe);
    head->addWidget(ui::label(name, "h2"));
    head->addStretch(1);
    v->addLayout(head);
    auto* d = ui::label(description, "muted");
    d->setWordWrap(true);
    v->addWidget(d);

    v->addWidget(ui::label("PSEUDOCODE", "caption"));
    auto* code = new QPlainTextEdit(pseudocode);
    code->setReadOnly(true);
    code->setFont(monospaceFont(12));
    code->setLineWrapMode(QPlainTextEdit::NoWrap);
    code->setFixedHeight(static_cast<int>(pseudocode.count('\n') + 1) * 19 + 22);
    v->addWidget(code);

    auto list = [&](const QString& title, const QStringList& items) {
        v->addWidget(ui::label(title, "caption"));
        for (const QString& s : items) {
            auto* l = ui::label("\u2022  " + s);
            l->setWordWrap(true);
            v->addWidget(l);
        }
    };
    list("ADVANTAGES", pros);
    list("DISADVANTAGES", cons);
    v->addStretch(1);
    return card;
}

QPlainTextEdit* traceBox(const twosum::Trace& t) {
    auto* e = new QPlainTextEdit;
    e->setReadOnly(true);
    e->setFont(monospaceFont(12));
    e->setLineWrapMode(QPlainTextEdit::NoWrap);
    QStringList lines;
    int n = 1;
    for (const auto& s : t.steps) {
        lines << QString("%1. %2%3").arg(n++, 2).arg(QString::fromStdString(s.action)).arg(s.matched ? "   <-- MATCH" : "");
        if (!s.state.empty()) lines << "     " + QString::fromStdString(s.state);
    }
    lines << (t.result.found ? QString("=> indices (%1, %2), values %3 + %4").arg(t.result.firstIndex).arg(t.result.secondIndex).arg(t.result.firstValue).arg(t.result.secondValue)
                             : QString("=> No Solution Found"));
    e->setPlainText(lines.join('\n'));
    e->setFixedHeight(lines.size() * 19 + 24);
    return e;
}

}  // namespace

ComparisonPage::ComparisonPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Algorithm Comparison", "How the two solutions work, what they cost in theory, and how that compares with the measurements.");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    auto* cols = new QHBoxLayout;
    cols->setSpacing(18);
    cols->addWidget(algorithmDetail(
        "Brute Force", "bruteforce",
        "Try every pair of positions (i, j) with i < j. The first pair whose sum equals the target is returned. j starts at i + 1, so an element is never paired with itself.",
        "function BRUTE_FORCE(nums, target):\n    n <- length(nums)\n    for i from 0 to n - 2:\n        for j from i + 1 to n - 1:\n            if nums[i] + nums[j] = target:\n                return (i, j)\n    return NO SOLUTION",
        {"Very simple and easy to verify.", "No extra memory (O(1)).", "No hashing: fast for very small arrays."},
        {"Time grows with the square of n: 10x more data takes about 100x longer.", "Impractical for large arrays."}), 1);
    cols->addWidget(algorithmDetail(
        "Hash Map (one pass)", "hashmap",
        "Walk through the array once. For each element look up target - element among the earlier elements; if present, the pair is complete. Otherwise remember the element and its index.",
        "function HASH_MAP(nums, target):\n    seen <- empty hash map        (value -> index)\n    for i from 0 to n - 1:\n        need <- target - nums[i]\n        if need is in seen:\n            return (seen[need], i)\n        if nums[i] is not in seen:\n            seen[nums[i]] <- i\n    return NO SOLUTION",
        {"Linear time on average (O(n)).", "Scales to large arrays.", "Lookup happens before insertion, so no element is reused."},
        {"Needs O(n) extra memory.", "Hashing and allocation add constant overhead; worst case O(n\u00B2) with many collisions."}), 1);
    page.body->addLayout(cols);

    // comparison table
    QVBoxLayout* tl = nullptr;
    QFrame* tableCard = ui::titledCard("Comparison table", &tl);
    auto* table = new QTableWidget(10, 3);
    table->setObjectName("comparisonTable");
    table->setHorizontalHeaderLabels({"Property", "Brute Force", "Hash Map"});
    const QStringList rows[] = {
        {"Time, best case", "O(1): first two elements match", "O(1): match found at index 1"},
        {"Time, average case", "O(n\u00B2)", "O(n)"},
        {"Time, worst case", "O(n\u00B2): n(n-1)/2 pair checks", "O(n) typical; O(n\u00B2) only with pathological collisions"},
        {"Auxiliary space", "O(1)", "O(n)"},
        {"Data structure", "none (two loops)", "std::unordered_map<int, size_t>"},
        {"Pair returned when several exist", "smallest first index, then smallest second index", "smallest second index (first pair completed by the scan)"},
        {"Duplicate values", "handled: indices i < j are always different", "handled: earliest index stored; lookup before insert"},
        {"Overflow safety", "64-bit sum", "64-bit complement, range-checked before lookup"},
        {"Depends on position of the solution", "strongly (solution at the end = worst case)", "weakly (stops at the first completed pair)"},
        {"Best suited for", "very small arrays, no extra memory", "medium and large arrays"},
    };
    for (int r = 0; r < 10; ++r)
        for (int c = 0; c < 3; ++c) {
            auto* it = new QTableWidgetItem(rows[r][c]);
            it->setFlags(Qt::ItemIsEnabled);
            if (c == 0) { QFont f = it->font(); f.setBold(true); it->setFont(f); }
            table->setItem(r, c, it);
        }
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setWordWrap(true);
    table->resizeRowsToContents();
    table->setFocusPolicy(Qt::NoFocus);
    int h = table->horizontalHeader()->height() + 4;
    for (int r = 0; r < table->rowCount(); ++r) h += table->rowHeight(r);
    table->setFixedHeight(h);
    tl->addWidget(table);
    page.body->addWidget(tableCard);

    // flowcharts
    QVBoxLayout* fl = nullptr;
    QFrame* flowCard = ui::titledCard("Visual explanation: flowcharts", &fl, "The same task, two control flows. Note the nested loop on the left and the single loop with a lookup on the right.");
    auto* flowRow = new QHBoxLayout;
    flowRow->setSpacing(18);
    flowBf_ = new FlowchartWidget;
    flowHm_ = new FlowchartWidget;
    flowRow->addWidget(flowBf_, 1);
    flowRow->addWidget(flowHm_, 1);
    fl->addLayout(flowRow);
    page.body->addWidget(flowCard);

    // worked example
    QVBoxLayout* wl = nullptr;
    QFrame* workCard = ui::titledCard("Worked example: nums = [8, 3, 12, 7, 5], target = 15", &wl,
                                      "Traces produced by the real step-by-step code. Both pairs are valid; they differ because of the selection rules.");
    const std::vector<twosum::Value> ex{8, 3, 12, 7, 5};
    auto* traces = new QHBoxLayout;
    traces->setSpacing(18);
    for (int k = 0; k < 2; ++k) {
        auto* col = new QVBoxLayout;
        col->addWidget(ui::label(k == 0 ? "Brute Force" : "Hash Map", k == 0 ? "bruteforce" : "hashmap"));
        col->addWidget(traceBox(k == 0 ? twosum::traceBruteForce(ex, 15) : twosum::traceHashMap(ex, 15)));
        col->addStretch(1);
        traces->addLayout(col, 1);
    }
    wl->addLayout(traces);
    page.body->addWidget(workCard);

    // theory vs measurement
    measuredHost_ = new QWidget;
    measuredLayout_ = new QVBoxLayout(measuredHost_);
    measuredLayout_->setContentsMargins(0, 0, 0, 0);
    page.body->addWidget(measuredHost_);
    page.body->addStretch(1);

    refreshTheme();
    connect(controller_, &AppController::benchmarkUpdated, this, &ComparisonPage::rebuildMeasured);
    rebuildMeasured();
}

void ComparisonPage::refreshTheme() {
    flowBf_->setDefinition(bruteForceFlowchart(currentPalette()));
    flowHm_->setDefinition(hashMapFlowchart(currentPalette()));
}

void ComparisonPage::rebuildMeasured() {
    while (QLayoutItem* it = measuredLayout_->takeAt(0)) {
        if (it->widget()) it->widget()->deleteLater();
        delete it;
    }
    QVBoxLayout* ml = nullptr;
    QFrame* card = ui::titledCard("Theory versus measurement", &ml,
                                  "When the input grows by a factor k, O(n\u00B2) predicts about k\u00B2 times more time and O(n) about k times more.");
    const auto& b = controller_->benchmark();
    if (!b || b->sizes.size() < 2) {
        ml->addWidget(new ui::EmptyState(b ? "Run a benchmark with at least two dataset sizes to compare growth."
                                           : "No benchmark has been run yet. Run one in the Benchmark Lab to see measured growth here."));
        measuredLayout_->addWidget(card);
        return;
    }
    auto* t = new QTableWidget(static_cast<int>(b->sizes.size()) - 1, 5);
    t->setObjectName("growthTable");
    t->setHorizontalHeaderLabels({"From n to n", "Size factor k", "Brute Force growth", "Hash Map growth", "Speedup at larger n"});
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->setFocusPolicy(Qt::NoFocus);
    auto fx = [](double v) { return QString::number(v, 'f', v >= 100 ? 0 : 2); };
    for (std::size_t i = 1; i < b->sizes.size(); ++i) {
        const auto& a = b->sizes[i - 1];
        const auto& c = b->sizes[i];
        const double k = static_cast<double>(c.size) / static_cast<double>(a.size);
        const int row = static_cast<int>(i) - 1;
        const QStringList cells = {
            QString("%1 \u2192 %2").arg(ui::formatInt(static_cast<long long>(a.size)), ui::formatInt(static_cast<long long>(c.size))),
            fx(k) + "\u00D7",
            QString("%1\u00D7  (O(n\u00B2) predicts %2\u00D7)").arg(fx(c.bruteForce.stats.average / a.bruteForce.stats.average), fx(k * k)),
            QString("%1\u00D7  (O(n) predicts %2\u00D7)").arg(fx(c.hashMap.stats.average / a.hashMap.stats.average), fx(k)),
            fx(c.speedup) + "\u00D7"};
        for (int col = 0; col < 5; ++col) {
            auto* it = new QTableWidgetItem(cells[col]);
            it->setFlags(Qt::ItemIsEnabled);
            t->setItem(row, col, it);
        }
    }
    t->setFixedHeight(t->horizontalHeader()->height() + t->rowCount() * 36 + 6);
    ml->addWidget(t);
    auto* note = ui::label("Measured growth rarely equals the prediction exactly: CPU caches, memory allocation in the hash map, timer resolution and background activity all play a role.", "muted");
    note->setWordWrap(true);
    ml->addWidget(note);
    measuredLayout_->addWidget(card);
}

}  // namespace gui
