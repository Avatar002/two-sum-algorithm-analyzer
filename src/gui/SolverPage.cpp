#include "SolverPage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QVBoxLayout>

#include "ArrayView.h"
#include "IconFactory.h"
#include "Theme.h"
#include "UiHelpers.h"
#include "benchmark/Benchmark.h"
#include "benchmark/TimeFormat.h"
#include "data/InputParser.h"

namespace gui {
namespace {

struct Example {
    const char* name;
    const char* array;
    const char* target;
};

const Example kExamples[] = {
    {"Specification example", "8, 3, 12, 7, 5", "15"},
    {"Duplicate numbers", "3, 3, 4, 7", "6"},
    {"Duplicates and several valid pairs", "3, 2, 4, 3", "6"},
    {"Negative numbers", "-3, 4, 3, 90", "0"},
    {"Zero values", "0, 4, 3, 0", "0"},
    {"Negative target", "10, -20, 5, -15", "-35"},
    {"No solution", "1, 2, 3, 4", "100"},
    {"Half of the target appears once", "1, 3, 4", "6"},
    {"Large values (sum exceeds 32 bits)", "2147483647, 2147483647, 5", "4294967294"},
    {"Overflow trap (must not wrap around)", "2147483647, 1", "-2147483648"},
};

QString str(twosum::Value v) { return QString::number(v); }

QScrollArea* scrollWrap(ArrayView* view) {
    auto* area = new QScrollArea;
    area->setWidget(view);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->viewport()->setAutoFillBackground(false);
    area->setFixedHeight(view->sizeHint().height() + 18);
    return area;
}

QString traceText(const twosum::Trace& t) {
    QStringList lines;
    int n = 1;
    for (const auto& s : t.steps) {
        QString line = QString("%1. %2").arg(n++, 3).arg(QString::fromStdString(s.action));
        if (s.matched) line += "   <-- MATCH";
        lines << line;
        if (!s.state.empty()) lines << "      " + QString::fromStdString(s.state);
    }
    if (t.truncated) lines << "... (trace truncated; the algorithm itself kept running)";
    lines << (t.result.found ? QString("Result: indices (%1, %2), values %3 and %4")
                                   .arg(t.result.firstIndex).arg(t.result.secondIndex).arg(t.result.firstValue).arg(t.result.secondValue)
                             : QString("Result: No Solution Found"));
    return lines.join('\n');
}

}  // namespace

SolverPage::SolverPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Two Sum Solver", "Enter an array and a target. The solver finds two different elements whose sum equals the target.");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(18);
    page.body->addLayout(columns, 1);

    // ---- input card ------------------------------------------------------
    QVBoxLayout* inputLayout = nullptr;
    QFrame* inputCard = ui::titledCard("Input", &inputLayout);
    inputCard->setFixedWidth(360);
    inputLayout->setSpacing(8);

    inputLayout->addWidget(ui::label("ARRAY", "caption"));
    arrayEdit_ = new QPlainTextEdit;
    arrayEdit_->setPlaceholderText("Comma or space separated, e.g.  8, 3, 12, 7, 5   or   [8 3 12 7 5]");
    arrayEdit_->setFixedHeight(88);
    arrayEdit_->setFont(monospaceFont(13));
    arrayEdit_->setObjectName("arrayInput");
    inputLayout->addWidget(arrayEdit_);

    inputLayout->addSpacing(4);
    inputLayout->addWidget(ui::label("TARGET", "caption"));
    targetEdit_ = new QLineEdit;
    targetEdit_->setPlaceholderText("e.g.  15");
    targetEdit_->setFont(monospaceFont(13));
    targetEdit_->setObjectName("targetInput");
    inputLayout->addWidget(targetEdit_);

    inputLayout->addSpacing(4);
    inputLayout->addWidget(ui::label("EXAMPLE DATASETS", "caption"));
    examples_ = new QComboBox;
    examples_->addItem("Choose an example...");
    for (const auto& e : kExamples) examples_->addItem(e.name);
    examples_->setObjectName("exampleBox");
    inputLayout->addWidget(examples_);

    inputLayout->addSpacing(4);
    inputLayout->addWidget(ui::label("ALGORITHM", "caption"));
    rbBrute_ = new QRadioButton("Brute Force  O(n\u00B2)");
    rbHash_ = new QRadioButton("Hash Map  O(n)");
    rbBoth_ = new QRadioButton("Run both and compare");
    rbBoth_->setChecked(true);
    rbBrute_->setObjectName("rbBrute");
    rbHash_->setObjectName("rbHash");
    rbBoth_->setObjectName("rbBoth");
    inputLayout->addWidget(rbBrute_);
    inputLayout->addWidget(rbHash_);
    inputLayout->addWidget(rbBoth_);

    error_ = ui::label("", "error");
    error_->setWordWrap(true);
    error_->setObjectName("solverError");
    error_->hide();
    inputLayout->addWidget(error_);

    auto* buttons = new QHBoxLayout;
    auto* solveBtn = ui::button("Solve", makeIcon(Icon::Play, currentPalette().onAccent), true);
    solveBtn->setObjectName("solveButton");
    auto* clearBtn = ui::button("Clear", makeIcon(Icon::Clear, currentPalette().textMuted));
    clearBtn->setObjectName("clearButton");
    buttons->addWidget(solveBtn, 1);
    buttons->addWidget(clearBtn);
    inputLayout->addSpacing(6);
    inputLayout->addLayout(buttons);
    inputLayout->addStretch(1);
    columns->addWidget(inputCard, 0, Qt::AlignTop);

    // ---- results ---------------------------------------------------------
    auto* right = new QVBoxLayout;
    right->setSpacing(14);
    placeholder_ = nullptr;
    auto* empty = new ui::EmptyState("Enter an array and a target, then press Solve.\nOr pick one of the example datasets.");
    empty->setObjectName("solverEmpty");
    right->addWidget(empty);
    resultsHost_ = new QWidget;
    results_ = new QVBoxLayout(resultsHost_);
    results_->setContentsMargins(0, 0, 0, 0);
    results_->setSpacing(14);
    resultsHost_->hide();
    right->addWidget(resultsHost_);

    showTrace_ = new QCheckBox("Show step-by-step trace");
    showTrace_->setObjectName("showTrace");
    showTrace_->hide();
    right->addWidget(showTrace_);
    traceTabs_ = new QTabWidget;
    bruteTrace_ = new QPlainTextEdit;
    hashTrace_ = new QPlainTextEdit;
    for (auto* e : {bruteTrace_, hashTrace_}) {
        e->setReadOnly(true);
        e->setFont(monospaceFont(12));
        e->setLineWrapMode(QPlainTextEdit::NoWrap);
        e->setMinimumHeight(220);
    }
    traceTabs_->addTab(bruteTrace_, "Brute Force");
    traceTabs_->addTab(hashTrace_, "Hash Map");
    traceTabs_->hide();
    right->addWidget(traceTabs_);
    right->addStretch(1);
    columns->addLayout(right, 1);

    connect(solveBtn, &QPushButton::clicked, this, &SolverPage::solve);
    connect(clearBtn, &QPushButton::clicked, this, &SolverPage::clearAll);
    connect(targetEdit_, &QLineEdit::returnPressed, this, &SolverPage::solve);
    connect(examples_, &QComboBox::activated, this, [this](int i) { if (i > 0) loadExample(i - 1); });
    connect(arrayEdit_, &QPlainTextEdit::textChanged, this, [this] { error_->hide(); arrayEdit_->setProperty("invalid", false); ui::repolish(arrayEdit_); });
    connect(targetEdit_, &QLineEdit::textChanged, this, [this] { error_->hide(); targetEdit_->setProperty("invalid", false); ui::repolish(targetEdit_); });
    connect(showTrace_, &QCheckBox::toggled, traceTabs_, &QWidget::setVisible);
}

int SolverPage::exampleCount() const { return static_cast<int>(std::size(kExamples)); }

void SolverPage::setInput(const QString& array, const QString& target) {
    arrayEdit_->setPlainText(array);
    targetEdit_->setText(target);
}

void SolverPage::loadExample(int index) {
    if (index < 0 || index >= exampleCount()) return;
    setInput(kExamples[index].array, kExamples[index].target);
    solve();
}

void SolverPage::clearAll() {
    arrayEdit_->clear();
    targetEdit_->clear();
    examples_->setCurrentIndex(0);
    error_->hide();
    clearResults();
    findChild<QWidget*>("solverEmpty")->show();
    resultsHost_->hide();
    showTrace_->hide();
    traceTabs_->hide();
    showTrace_->setChecked(false);
}

void SolverPage::clearResults() {
    while (QLayoutItem* item = results_->takeAt(0)) {
        if (QWidget* w = item->widget()) {
            w->hide();
            w->setParent(nullptr);  // detach now so stale cards can never be found or shown
            w->deleteLater();
        }
        delete item;
    }
}

void SolverPage::showError(const QString& message) {
    error_->setText(message);
    error_->show();
}

void SolverPage::solve() {
    const auto parsed = twosum::parseValueList(arrayEdit_->toPlainText().toStdString());
    const auto target = twosum::parseTarget(targetEdit_->text().toStdString());
    if (!parsed.ok || !target.ok) {
        arrayEdit_->setProperty("invalid", !parsed.ok);
        targetEdit_->setProperty("invalid", !target.ok);
        ui::repolish(arrayEdit_);
        ui::repolish(targetEdit_);
        showError(QString::fromStdString(!parsed.ok ? "Array: " + parsed.error : "Target: " + target.error));
        // results of an earlier, different input must not stay on screen next to the error
        clearResults();
        resultsHost_->hide();
        findChild<QWidget*>("solverEmpty")->show();
        showTrace_->hide();
        traceTabs_->hide();
        return;
    }
    error_->hide();
    const auto& nums = parsed.values;
    const twosum::Sum tgt = target.target;
    const Palette& pal = currentPalette();

    clearResults();
    findChild<QWidget*>("solverEmpty")->hide();
    resultsHost_->show();

    // input summary
    QVBoxLayout* inLayout = nullptr;
    QFrame* inCard = ui::titledCard("Input", &inLayout);
    auto* av = new ArrayView;
    av->setValues(nums);
    av->setObjectName("inputArrayView");
    inLayout->addWidget(scrollWrap(av));
    inLayout->addWidget(ui::label(QString("Array of %1 value(s)    Target: %2").arg(nums.size()).arg(ui::formatInt(tgt)), "muted"));
    results_->addWidget(inCard);

    const bool runBrute = !rbHash_->isChecked();
    const bool runHash = !rbBrute_->isChecked();
    twosum::TwoSumResult bf, hm;
    double bfNs = 0, hmNs = 0;
    if (runBrute) bfNs = twosum::measureOnce(twosum::Algorithm::BruteForce, nums, tgt, bf);
    if (runHash) hmNs = twosum::measureOnce(twosum::Algorithm::HashMap, nums, tgt, hm);
    if (runBrute) results_->addWidget(buildResultCard(twosum::Algorithm::BruteForce, nums, tgt, bf, bfNs));
    if (runHash) results_->addWidget(buildResultCard(twosum::Algorithm::HashMap, nums, tgt, hm, hmNs));

    if (runBrute && runHash) {
        QString text;
        const char* role = "ok";
        if (bf.found != hm.found) {
            text = "The algorithms disagree about whether a solution exists. This indicates a bug.";
            role = "error";
        } else if (!bf.found) {
            text = "Both algorithms agree: no two different elements sum to the target.";
        } else if (bf.firstIndex == hm.firstIndex && bf.secondIndex == hm.secondIndex) {
            text = "Both algorithms returned the same pair of indices.";
        } else {
            text = QString("Both pairs are valid but different. Brute Force returns the pair with the smallest first index; "
                           "Hash Map returns the pair that is completed first while scanning left to right (smallest second index).");
        }
        auto* agree = ui::label(text, role);
        agree->setWordWrap(true);
        agree->setObjectName("agreementLabel");
        results_->addWidget(agree);
    }
    auto* note = ui::label(QString("Execution times are single runs and only indicative (timer resolution is about %1). "
                                   "Use the Benchmark Lab for repeated, averaged measurements.")
                               .arg(QString::fromStdString(twosum::formatDuration(twosum::estimateTimerResolutionNs()))), "muted");
    note->setWordWrap(true);
    results_->addWidget(note);

    // traces
    bruteTrace_->setPlainText(runBrute ? traceText(twosum::traceBruteForce(nums, tgt)) : "Brute Force was not run.");
    hashTrace_->setPlainText(runHash ? traceText(twosum::traceHashMap(nums, tgt)) : "Hash Map was not run.");
    showTrace_->show();
    traceTabs_->setVisible(showTrace_->isChecked());
    (void)pal;
}

QWidget* SolverPage::buildResultCard(twosum::Algorithm alg, const std::vector<twosum::Value>& nums, twosum::Sum target,
                                     const twosum::TwoSumResult& r, double ns) {
    const Palette& pal = currentPalette();
    const bool brute = alg == twosum::Algorithm::BruteForce;
    const QColor color = brute ? pal.brute : pal.hash;
    const QString key = brute ? "bruteforce" : "hashmap";

    QFrame* card = ui::card();
    card->setObjectName("resultCard_" + key);
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(20, 16, 20, 18);
    v->setSpacing(12);

    auto* head = new QHBoxLayout;
    auto* stripe = new QFrame;
    stripe->setProperty("stripe", key);
    stripe->setFixedSize(4, 20);
    head->addWidget(stripe);
    auto* name = ui::label(QString::fromStdString(twosum::algorithmName(alg)), "h2");
    head->addWidget(name);
    head->addWidget(ui::label(QString::fromStdString(brute ? "O(n\u00B2) time, O(1) space" : "O(n) time, O(n) space"), "muted"));
    head->addStretch(1);
    auto* chip = new QLabel;
    chip->setObjectName("status_" + key);
    ui::setChip(chip, r.found ? "Solution Found" : "No Solution Found", r.found ? ui::Chip::Pass : ui::Chip::Warn);
    head->addWidget(chip);
    v->addLayout(head);

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(4);
    auto stat = [&](int row, int col, const QString& caption, const QString& value, const char* objName) {
        auto* t = ui::tile();
        auto* tl = new QVBoxLayout(t);
        tl->setContentsMargins(12, 8, 12, 9);
        tl->setSpacing(2);
        tl->addWidget(ui::label(caption.toUpper(), "caption"));
        auto* val = ui::label(value, "h2");
        val->setObjectName(QString("%1_%2").arg(objName, key));
        tl->addWidget(val);
        grid->addWidget(t, row, col);
    };
    stat(0, 0, "First number", r.found ? str(r.firstValue) : "\u2014", "firstValue");
    stat(0, 1, "Second number", r.found ? str(r.secondValue) : "\u2014", "secondValue");
    stat(0, 2, "Execution time", QString::fromStdString(twosum::formatDuration(ns)), "time");
    stat(1, 0, "First index", r.found ? QString::number(r.firstIndex) : "\u2014", "firstIndex");
    stat(1, 1, "Second index", r.found ? QString::number(r.secondIndex) : "\u2014", "secondIndex");
    stat(1, 2, "Check", r.found ? QString("%1 + %2 = %3").arg(r.firstValue).arg(r.secondValue).arg(ui::formatInt(target)) : QString("no pair sums to %1").arg(ui::formatInt(target)), "check");
    for (int c = 0; c < 3; ++c) grid->setColumnStretch(c, 1);
    v->addLayout(grid);
    auto* av = new ArrayView;
    av->setValues(nums);
    if (r.found) av->setMarks({{static_cast<int>(r.firstIndex), color}, {static_cast<int>(r.secondIndex), color}});
    av->setObjectName("resultArrayView_" + key);
    v->addWidget(scrollWrap(av));
    return card;
}

}  // namespace gui
