#include "SettingsPage.h"

#include <QFormLayout>
#include <QGroupBox>
#include <QVBoxLayout>

#include "UiHelpers.h"
#include "data/InputParser.h"

namespace gui {

SettingsPage::SettingsPage(AppController* controller, QWidget* parent) : QWidget(parent), controller_(controller) {
    auto page = ui::makePage("Settings", "Changes apply immediately and are saved for the next start.");
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->addWidget(page.root);

    auto makeGroup = [&](const QString& title) {
        auto* g = new QGroupBox(title);
        auto* f = new QFormLayout(g);
        f->setLabelAlignment(Qt::AlignLeft);
        f->setHorizontalSpacing(24);
        f->setVerticalSpacing(12);
        page.body->addWidget(g);
        return f;
    };

    auto* a = makeGroup("Appearance");
    theme_ = new QComboBox;
    theme_->addItems({"Dark (charcoal)", "Light"});
    a->addRow("Theme", theme_);

    auto* b = makeGroup("Benchmark defaults");
    reps_ = new QSpinBox;
    reps_->setRange(1, 50);
    sizes_ = new QLineEdit;
    sizesError_ = ui::label("", "error");
    sizesError_->hide();
    placement_ = new QComboBox;
    for (auto p : {twosum::SolutionPlacement::Start, twosum::SolutionPlacement::Middle, twosum::SolutionPlacement::End})
        placement_->addItem(QString::fromStdString(twosum::placementName(p)));
    seed_ = new QSpinBox;
    seed_->setRange(0, 2147483647);
    warmup_ = new QCheckBox("Run one unrecorded warm-up per algorithm");
    b->addRow("Trials per algorithm (required: 5)", reps_);
    b->addRow("Dataset sizes (required: 100, 1000, 10000)", sizes_);
    b->addRow("", sizesError_);
    b->addRow("Solution position", placement_);
    b->addRow("Random seed", seed_);
    b->addRow("", warmup_);

    auto* c = makeGroup("CSV export");
    delimiter_ = new QComboBox;
    delimiter_->addItems({"Comma ( , )", "Semicolon ( ; )  - for Excel with regional settings"});
    unit_ = new QComboBox;
    unit_->addItems({"Nanoseconds (ns)", "Microseconds (\u00B5s)", "Milliseconds (ms)"});
    decimals_ = new QSpinBox;
    decimals_->setRange(0, 6);
    bom_ = new QCheckBox("Write a UTF-8 byte-order mark (helps Excel show \u00B5 correctly)");
    c->addRow("Delimiter", delimiter_);
    c->addRow("Time unit", unit_);
    c->addRow("Decimal places", decimals_);
    c->addRow("", bom_);

    auto* d = makeGroup("Correctness tests");
    randomTests_ = new QSpinBox;
    randomTests_->setRange(0, 5000);
    testSeed_ = new QSpinBox;
    testSeed_->setRange(0, 2147483647);
    d->addRow("Random test cases", randomTests_);
    d->addRow("Random test seed", testSeed_);

    auto* reset = ui::button("Restore default settings");
    page.body->addWidget(reset, 0, Qt::AlignLeft);
    page.body->addStretch(1);

    load();
    for (QSpinBox* s : {reps_, decimals_, randomTests_, seed_, testSeed_}) connect(s, &QSpinBox::valueChanged, this, &SettingsPage::apply);
    for (QComboBox* cb : {theme_, placement_, delimiter_, unit_}) connect(cb, &QComboBox::currentIndexChanged, this, &SettingsPage::apply);
    for (QCheckBox* cb : {warmup_, bom_}) connect(cb, &QCheckBox::toggled, this, &SettingsPage::apply);
    connect(sizes_, &QLineEdit::editingFinished, this, &SettingsPage::apply);
    connect(reset, &QPushButton::clicked, this, [this] {
        AppSettings defaults;
        defaults.lastExportDir = controller_->settings().lastExportDir;
        controller_->setSettings(defaults);
        load();
    });
}

void SettingsPage::load() {
    loading_ = true;
    const AppSettings& s = controller_->settings();
    theme_->setCurrentIndex(s.theme == ThemeMode::Light ? 1 : 0);
    reps_->setValue(s.repetitions);
    sizes_->setText(s.sizes);
    placement_->setCurrentIndex(static_cast<int>(s.placement));
    seed_->setValue(static_cast<int>(qMin<quint32>(s.seed, 2147483647u)));
    warmup_->setChecked(s.warmup);
    delimiter_->setCurrentIndex(s.csvDelimiter == ';' ? 1 : 0);
    unit_->setCurrentIndex(static_cast<int>(s.csvUnit));
    decimals_->setValue(s.csvDecimals);
    bom_->setChecked(s.csvBom);
    randomTests_->setValue(s.randomTests);
    testSeed_->setValue(static_cast<int>(qMin<quint32>(s.testSeed, 2147483647u)));
    sizesError_->hide();
    loading_ = false;
}

void SettingsPage::apply() {
    if (loading_) return;
    AppSettings s = controller_->settings();
    const auto parsed = twosum::parseSizeList(sizes_->text().toStdString());
    if (parsed.ok) {
        sizesError_->hide();
        s.sizes = sizes_->text().trimmed();
    } else {
        sizesError_->setText(QString::fromStdString(parsed.error) + " The previous value is kept.");
        sizesError_->show();
    }
    s.theme = theme_->currentIndex() == 1 ? ThemeMode::Light : ThemeMode::Dark;
    s.repetitions = reps_->value();
    s.placement = static_cast<twosum::SolutionPlacement>(placement_->currentIndex());
    s.seed = static_cast<quint32>(seed_->value());
    s.warmup = warmup_->isChecked();
    s.csvDelimiter = delimiter_->currentIndex() == 1 ? QChar(';') : QChar(',');
    s.csvUnit = static_cast<twosum::TimeUnit>(unit_->currentIndex());
    s.csvDecimals = decimals_->value();
    s.csvBom = bom_->isChecked();
    s.randomTests = randomTests_->value();
    s.testSeed = static_cast<quint32>(testSeed_->value());
    controller_->setSettings(s);
}

}  // namespace gui
