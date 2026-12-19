#include "Settings.h"

#include <QSettings>

namespace gui {
namespace {
QSettings store() { return QSettings("TwoSumAnalyzer", "TwoSumAlgorithmAnalyzer"); }
}

twosum::CsvOptions AppSettings::csvOptions() const {
    twosum::CsvOptions o;
    o.delimiter = csvDelimiter.toLatin1();
    o.utf8Bom = csvBom;
    o.unit = csvUnit;
    o.decimals = csvDecimals;
    return o;
}

AppSettings AppSettings::load() {
    AppSettings s;
    QSettings q = store();
    s.theme = q.value("theme", "dark").toString() == "light" ? ThemeMode::Light : ThemeMode::Dark;
    s.repetitions = qBound(1, q.value("repetitions", s.repetitions).toInt(), 50);
    s.sizes = q.value("sizes", s.sizes).toString();
    s.placement = static_cast<twosum::SolutionPlacement>(qBound(0, q.value("placement", 2).toInt(), 2));
    s.seed = q.value("seed", s.seed).toUInt();
    s.warmup = q.value("warmup", s.warmup).toBool();
    s.csvDelimiter = q.value("csvDelimiter", ",").toString().left(1).at(0);
    if (s.csvDelimiter != ',' && s.csvDelimiter != ';') s.csvDelimiter = ',';
    s.csvBom = q.value("csvBom", s.csvBom).toBool();
    s.csvUnit = static_cast<twosum::TimeUnit>(qBound(0, q.value("csvUnit", 0).toInt(), 2));
    s.csvDecimals = qBound(0, q.value("csvDecimals", s.csvDecimals).toInt(), 6);
    s.lastExportDir = q.value("lastExportDir").toString();
    s.randomTests = qBound(0, q.value("randomTests", s.randomTests).toInt(), 5000);
    s.testSeed = q.value("testSeed", s.testSeed).toUInt();
    return s;
}

void AppSettings::save() const {
    QSettings q = store();
    q.setValue("theme", theme == ThemeMode::Light ? "light" : "dark");
    q.setValue("repetitions", repetitions);
    q.setValue("sizes", sizes);
    q.setValue("placement", static_cast<int>(placement));
    q.setValue("seed", seed);
    q.setValue("warmup", warmup);
    q.setValue("csvDelimiter", QString(csvDelimiter));
    q.setValue("csvBom", csvBom);
    q.setValue("csvUnit", static_cast<int>(csvUnit));
    q.setValue("csvDecimals", csvDecimals);
    q.setValue("lastExportDir", lastExportDir);
    q.setValue("randomTests", randomTests);
    q.setValue("testSeed", testSeed);
}

}  // namespace gui
