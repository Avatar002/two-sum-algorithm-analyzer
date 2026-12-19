#pragma once
// User settings persisted with QSettings.

#include <QString>

#include "Theme.h"
#include "benchmark/TimeFormat.h"
#include "data/DatasetGenerator.h"
#include "exporters/CsvExporter.h"

namespace gui {

struct AppSettings {
    ThemeMode theme = ThemeMode::Dark;

    // benchmark defaults
    int repetitions = 5;                        // required university default
    QString sizes = "100, 1000, 10000";         // required minimum sizes
    twosum::SolutionPlacement placement = twosum::SolutionPlacement::End;
    quint32 seed = 20240607;
    bool warmup = false;

    // CSV export
    QChar csvDelimiter = ',';
    bool csvBom = false;
    twosum::TimeUnit csvUnit = twosum::TimeUnit::Nanoseconds;
    int csvDecimals = 3;
    QString lastExportDir;

    // correctness tests
    int randomTests = 500;
    quint32 testSeed = 12345;

    twosum::CsvOptions csvOptions() const;

    static AppSettings load();
    void save() const;
};

}  // namespace gui
