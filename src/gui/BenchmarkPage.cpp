#include "BenchmarkPage.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "IconFactory.h"
#include "UiHelpers.h"
#include "benchmark/TimeFormat.h"
#include "data/InputParser.h"

namespace gui {

BenchmarkPage::BenchmarkPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Benchmark Lab",
                             "Measure both algorithms on identical datasets. Each algorithm runs the chosen number of trials per dataset size; "
                             "the default of 5 is the recommended university benchmark.", false);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    auto* columns = new QHBoxLayout;
    columns->setSpacing(18);
    page.body->addLayout(columns, 1);

    // ---- controls --------------------------------------------------------
    QVBoxLayout* c = nullptr;
    QFrame* controls = ui::titledCard("Experiment", &c);
    controls->setFixedWidth(360);
    c->setSpacing(8);

    c->addWidget(ui::label("DATASET SIZES", "caption"));
    sizes_ = new QLineEdit;
    sizes_->setObjectName("sizesEdit");
    sizes_->setPlaceholderText("e.g. 100, 1000, 10000");
    c->addWidget(sizes_);
    auto* presets = new QHBoxLayout;
    presets->setSpacing(6);
    struct Preset { const char* label; const char* sizes; };
    for (const Preset& p : {Preset{"Required", "100, 1000, 10000"}, Preset{"+ 50,000", "100, 1000, 10000, 50000"},
                            Preset{"+ 100,000", "100, 1000, 10000, 50000, 100000"}}) {
        auto* b = ui::button(p.label);
        b->setStyleSheet("padding: 4px 10px;");
        connect(b, &QPushButton::clicked, this, [this, s = QString(p.sizes)] { sizes_->setText(s); });
        presets->addWidget(b);
        inputs_ << b;
    }
    presets->addStretch(1);
    c->addLayout(presets);
    auto* hint = ui::label("Brute Force is O(n\u00B2): 100,000 elements can take several seconds per trial.", "muted");
    hint->setWordWrap(true);
    c->addWidget(hint);

    c->addSpacing(4);
    c->addWidget(ui::label("TRIALS PER ALGORITHM", "caption"));
    auto* repsRow = new QHBoxLayout;
    reps_ = new QSpinBox;
    reps_->setRange(1, 50);
    reps_->setObjectName("repsSpin");
    repsRow->addWidget(reps_);
    auto* reset5 = ui::button("Reset to 5");
    reset5->setProperty("flat", true);
    connect(reset5, &QPushButton::clicked, this, [this] { reps_->setValue(5); });
    repsRow->addWidget(reset5);
    repsRow->addStretch(1);
    c->addLayout(repsRow);
    inputs_ << reset5;

    c->addSpacing(4);
    c->addWidget(ui::label("SOLUTION POSITION", "caption"));
    placement_ = new QComboBox;
    for (auto p : {twosum::SolutionPlacement::Start, twosum::SolutionPlacement::Middle, twosum::SolutionPlacement::End})
        placement_->addItem(QString::fromStdString(twosum::placementName(p)));
    c->addWidget(placement_);

    c->addSpacing(4);
    c->addWidget(ui::label("RANDOM SEED", "caption"));
    seed_ = new QSpinBox;
    seed_->setRange(0, 2147483647);
    c->addWidget(seed_);

    warmup_ = new QCheckBox("Unrecorded warm-up run before the trials");
    c->addWidget(warmup_);
    inputs_ << sizes_ << reps_ << placement_ << seed_ << warmup_;

    error_ = ui::label("", "error");
    error_->setWordWrap(true);
    error_->setObjectName("benchError");
    error_->hide();
    c->addWidget(error_);

    auto* buttons = new QHBoxLayout;
    startBtn_ = ui::button("Start Benchmark", makeIcon(Icon::Play, currentPalette().onAccent), true);
    startBtn_->setObjectName("startBenchmark");
    cancelBtn_ = ui::button("Cancel", makeIcon(Icon::Stop, currentPalette().danger));
    cancelBtn_->setProperty("danger", true);
    cancelBtn_->setObjectName("cancelBenchmark");
    cancelBtn_->setEnabled(false);
    buttons->addWidget(startBtn_, 1);
    buttons->addWidget(cancelBtn_);
    c->addSpacing(6);
    c->addLayout(buttons);

    progress_ = new QProgressBar;
    progress_->setObjectName("benchProgress");
    progress_->setTextVisible(true);
    progress_->setRange(0, 1);
    progress_->setValue(0);
    c->addWidget(progress_);
    status_ = ui::label("Ready.", "muted");
    status_->setWordWrap(true);
    status_->setObjectName("benchStatus");
    c->addWidget(status_);

    c->addStretch(1);
    const bool release = twosum::buildTypeDescription().rfind("Release", 0) == 0;
    auto* env = ui::label(QString("Build: %1\nTimer resolution: about %2")
                              .arg(QString::fromStdString(twosum::buildTypeDescription()))
                              .arg(QString::fromStdString(twosum::formatDuration(twosum::estimateTimerResolutionNs()))),
                          release ? "muted" : "warn");
    env->setWordWrap(true);
    c->addWidget(env);
    columns->addWidget(controls, 0, Qt::AlignTop);

    // ---- results ---------------------------------------------------------
    auto* right = new QVBoxLayout;
    right->setSpacing(12);
    table_ = new BenchmarkTable(BenchmarkTable::Mode::Full);
    table_->setObjectName("benchTable");
    table_->setMinimumHeight(190);
    right->addWidget(table_, 2);
    footnote_ = ui::label("\u2020 Some trials were shorter than 10 times the timer resolution, so those values have limited precision.", "warn");
    footnote_->setWordWrap(true);
    footnote_->hide();
    right->addWidget(footnote_);
    chart_ = new ChartPanel(ChartKind::TimeVsSize);
    right->addWidget(chart_, 3);
    columns->addLayout(right, 1);

    connect(startBtn_, &QPushButton::clicked, this, &BenchmarkPage::startBenchmark);
    connect(cancelBtn_, &QPushButton::clicked, this, &BenchmarkPage::cancelBenchmark);

    connect(controller_, &AppController::settingsChanged, this, [this] { if (!controller_->isBenchmarkRunning()) loadDefaults(); });
    connect(controller_, &AppController::benchmarkProgress, this, [this](const twosum::BenchmarkProgress& p) {
        progress_->setValue(p.stepsDone);
        const QString size = ui::formatInt(static_cast<long long>(p.datasetSize));
        if (p.trial == 0)
            setStatus(QString("Size %1 of %2 (n = %3): generating dataset...").arg(p.sizeIndex + 1).arg(p.sizeCount).arg(size));
        else
            setStatus(QString("Size %1 of %2 (n = %3): %4 trial %5 of %6 done").arg(p.sizeIndex + 1).arg(p.sizeCount).arg(size)
                          .arg(QString::fromStdString(twosum::algorithmName(p.algorithm))).arg(p.trial).arg(p.repetitions));
    });
    connect(controller_, &AppController::benchmarkSizeDone, this, [this](const twosum::SizeBenchmark& s) {
        live_.sizes.push_back(s);
        table_->appendSize(s);
        footnote_->setVisible(table_->hasUnreliableTimings());
        chart_->setResult(&live_);
    });
    connect(controller_, &AppController::benchmarkStarted, this, [this](const twosum::BenchmarkConfig& cfg) {
        live_ = twosum::BenchmarkResult();
        live_.config = cfg;
        table_->reset(cfg.repetitions);
        footnote_->hide();
        chart_->setResult(nullptr);
        progress_->setRange(0, 2 * cfg.repetitions * static_cast<int>(cfg.sizes.size()));
        progress_->setValue(0);
        setRunning(true);
        setStatus("Starting...");
    });
    connect(controller_, &AppController::benchmarkFinished, this, [this](bool cancelled) {
        setRunning(false);
        if (cancelled) {
            setStatus("Cancelled. Completed dataset sizes stay visible here, but a cancelled run is not saved as a result.", "warn");
        } else {
            const auto& r = *controller_->benchmark();
            setStatus(QString("Finished in %1 s. All results verified as valid pairs: %2.")
                          .arg(r.totalSeconds, 0, 'f', 2).arg(r.allResultsValid() ? "yes" : "NO"), r.allResultsValid() ? "ok" : "error");
            progress_->setValue(progress_->maximum());
        }
    });

    connect(controller_, &AppController::benchmarkUpdated, this, [this] {
        if (controller_->isBenchmarkRunning() && false) return;
        table_->setResult(*controller_->benchmark());
        footnote_->setVisible(table_->hasUnreliableTimings());
        chart_->setResult(&*controller_->benchmark());
    });

    loadDefaults();
    if (controller_->benchmark()) {
        table_->setResult(*controller_->benchmark());
        chart_->setResult(&*controller_->benchmark());
    } else {
        table_->reset(controller_->settings().repetitions);
    }
}

void BenchmarkPage::loadDefaults() {
    const AppSettings& s = controller_->settings();
    sizes_->setText(s.sizes);
    reps_->setValue(s.repetitions);
    placement_->setCurrentIndex(static_cast<int>(s.placement));
    seed_->setValue(static_cast<int>(qMin<quint32>(s.seed, 2147483647u)));
    warmup_->setChecked(s.warmup);
}

void BenchmarkPage::refreshTheme() {
    chart_->refreshTheme();
    if (controller_->benchmark() && !controller_->isBenchmarkRunning()) table_->setResult(*controller_->benchmark());
}

void BenchmarkPage::setStatus(const QString& text, const char* role) {
    status_->setText(text);
    ui::setRole(status_, role);
}

void BenchmarkPage::setRunning(bool running) {
    for (QWidget* w : inputs_) w->setEnabled(!running);
    startBtn_->setEnabled(!running);
    cancelBtn_->setEnabled(running);
}

bool BenchmarkPage::readConfig(twosum::BenchmarkConfig* cfg, QString* error) {
    const auto sizes = twosum::parseSizeList(sizes_->text().toStdString());
    if (!sizes.ok) { *error = QString::fromStdString(sizes.error); return false; }
    cfg->sizes = sizes.sizes;
    cfg->repetitions = reps_->value();
    cfg->seed = static_cast<std::uint32_t>(seed_->value());
    cfg->placement = static_cast<twosum::SolutionPlacement>(placement_->currentIndex());
    cfg->warmup = warmup_->isChecked();
    return true;
}

void BenchmarkPage::startBenchmark() {
    twosum::BenchmarkConfig cfg;
    QString err;
    if (!readConfig(&cfg, &err) || !(err = controller_->startBenchmark(cfg)).isEmpty()) {
        error_->setText(err);
        error_->show();
        return;
    }
    error_->hide();
}

void BenchmarkPage::startWithDefaults() {
    loadDefaults();
    startBenchmark();
}

void BenchmarkPage::cancelBenchmark() {
    controller_->cancelBenchmark();
    cancelBtn_->setEnabled(false);
    setStatus("Cancelling... the trial in progress has to finish first.", "warn");
}

}  // namespace gui
