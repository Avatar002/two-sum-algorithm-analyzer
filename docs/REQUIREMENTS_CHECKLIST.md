# Requirements checklist

Status values: **Done** (implemented and verified as described), **Done, with note**, **Not verified** (written but not possible to run in the development environment).
Verification environment: Ubuntu 24.04, GCC 13.3, CMake 3.28, Qt 6.4.2 (Qt `offscreen` platform), single-CPU virtual machine.
"GUI test" = an automated scenario in `tests/test_gui.cpp` that drives the real widgets with simulated clicks and typing; "unit test" = `tests/test_core.cpp`.

## Core algorithms (section 3)

| Requirement | Status | Evidence |
|---|---|---|
| Brute Force: genuine nested loops, indices returned, no element reuse, duplicates / negatives / zero, no overflow | Done | `src/algorithms/TwoSum.cpp` (`solveBruteForce`, 64-bit sum); predefined tests 6-17, 22-28; differential unit test (20,000 cases) |
| Hash Map: genuine one pass with `std::unordered_map`, complement, earliest index stored, no reuse, no overflow | Done | `solveHashMap`; lookup before insert; complement range-checked (`complementOf`) |
| Consistent pair-selection rule, compatible result structures | Done, with note | Rules documented in `TwoSum.h`; both return `TwoSumResult`. The two rules can give different valid pairs (e.g. the specification example: 8+7 vs 3+12), as the brief anticipates |
| Complexities documented (O(n²)/O(1), O(n)/O(n)) | Done | Comparison page, report sections 8-9 |

## Edge cases and correctness (section 4)

| Requirement | Status | Evidence |
|---|---|---|
| Empty, single, two-element, duplicates, negatives, zero, negative target, multiple pairs, no solution, large values, INT_MIN/INT_MAX | Done | 28 predefined cases in `TestSuite.cpp`, shown on the Test Cases page |
| For each test: run both, verify existence, valid and different indices, sum, compare | Done | `evaluateTest()`; mutation check: injected overflow bug (10 checks fail) and element-reuse bug (17 checks fail) |
| Do not require identical indices | Done | Validity-based checks; "agreement" means both found / both not found |
| Display total, passed, failed, pass %, overall status | Done | Test Cases page, Overview; GUI test `testsPageRunsAllTests` |
| Predefined and random cases | Done | 28 predefined + 500 seeded random (count and seed configurable) with an independent sort + two-pointer oracle |
| Result of the delivered run | Done | 528 tests, 528 passed, 0 failed, PASSED (`reports/summary.json`) |

## Benchmark engine (section 5)

| Requirement | Status | Evidence |
|---|---|---|
| Sizes 100 / 1,000 / 10,000 at minimum | Done | Defaults; delivered run also used 50,000 and 100,000 |
| Same array + target to both; guaranteed valid target | Done | `generateBenchmarkDataset` (planted pair, verified unique); unit test |
| 5 trials per algorithm by default, all 10 measurements recorded | Done | `BenchmarkConfig::repetitions = 5`; unit and GUI tests assert 5 trials each |
| Average, speedup, save results, update tables/charts | Done | `runBenchmark`; Benchmark Lab and Reports pages; unit test checks average and speedup formulas |
| Repetition count changeable, 5 stays default | Done | Spin box 1-50, "Reset to 5", Settings |
| `std::chrono::steady_clock`, only the algorithm timed | Done | `timeOnce()` in `Benchmark.cpp` |
| Optimisation-resistant, fixed seeds, identical conditions | Done | Barrier + result consumed after timing + no LTO; seed stored with results |
| Limitations explained, no fabricated values | Done | Report section 21, README; all values come from `runBenchmark` |
| Readable units | Done | ns / µs / ms / s (`formatDuration`) |
| Very small times handled | Done | Timer resolution estimated; trials < 10× resolution flagged with a dagger |

## CSV export (section 6)

| Requirement | Status | Evidence |
|---|---|---|
| Columns: size, algorithm, Trial 1-5, average, unit, speedup | Done | `CsvExporter.cpp`; unit and GUI tests assert the header and row count (extra columns after the required ones) |
| Proper CSV quoting, user chooses location, errors handled, success/failure notification | Done | RFC 4180 quoting; save dialog; atomic `QSaveFile`; GUI test writes to an unwritable path and checks the error |
| Real data only; sample structure documented as sample | Done | README shows a placeholder layout, clearly marked as not measured; real file in `data/benchmarks/` |

## GUI (section 7)

| Requirement | Status | Evidence |
|---|---|---|
| Qt 6 Widgets, professional dark design, consistent, no fake buttons | Done, with note | Screenshots in `docs/screenshots/`. Visual quality is a judgement call; a light theme is also provided |
| Sidebar with 7 pages, all functional | Done | GUI test `navigationButtonsOpenEveryPage` |
| Overview (description, algorithm cards, complexity, latest results, test summary, comparison chart, quick actions, no fake stats) | Done | Empty states verified in the first screenshot run; GUI test checks the Overview mirrors real results |
| Solver (input, algorithm choice, run both, clear, examples, validation, highlighted result, time, status) | Done | GUI tests `solverSpecExampleBothAlgorithms`, `solverValidation`, `solverNoSolutionAndSingleAlgorithm`, `everyExampleRunsAndAgreesOnExistence` |
| Comma and space separated input | Done | Parser tests; also newlines, `[ ]`, Arabic-Indic digits |
| Algorithm Comparison (descriptions, pseudocode, complexity, pros/cons, table, visual explanation) | Done | Page + flowcharts + worked example + theory-vs-measurement table |
| Benchmark Lab (sizes, repetitions, start, cancel, progress, table, speedup), responsive, `QThread`, safe cancel/cleanup, no widget access from worker | Done | `BenchmarkWorker` + `AppController`; GUI tests `benchmarkRunsOnWorkerThread`, `benchmarkCanBeCancelled` |
| Test Cases page with all columns and re-run button | Done | `TestCasesPage`; GUI test |
| Reports page (summaries, tables, charts, export CSV, generate report) | Done | `ReportsPage`; GUI tests `csvExportContainsMeasuredValues`, `reportContainsRealData` |
| Settings that really work | Done | Theme, trials, sizes, placement, seed, warm-up, CSV options, random tests; GUI tests `settingsPersistAndThemeSwitches`, `csvPreferencesAreApplied` |

## Charts (section 8)

| Requirement | Status | Evidence |
|---|---|---|
| 4 charts from real measurements, updated after each benchmark, labels, units, legends | Done | `ChartFactory.cpp`; GUI tests check charts render and fill the image; exported PNGs in `reports/charts/` |
| Log axes labelled; empty state instead of invented data | Done, with note | Log scale is implemented by plotting log10 values on an axis with real-unit labels (Qt's log axis cannot show units); empty states in `ChartPanel` |

## Technical report (section 9)

| Requirement | Status | Evidence |
|---|---|---|
| 23 sections, Markdown source + PDF | Done | `reports/Technical_Report.md/.pdf` (11 pages); GUI test asserts all 23 headings, no unreplaced template tokens |
| Real data, charts, tables, flowcharts; template when nothing measured | Done | Generated by the app; GUI test `reportTemplateWithoutMeasurements`; PDF contains the 6 images (regression test) |
| No unsupported claims | Done, with note | Analysis text is derived from the data; deviations from theory are described as possible causes, not proven ones |

## Presentation and demo (section 10)

| Requirement | Status | Evidence |
|---|---|---|
| PowerPoint with the 15 required topics | Done | `presentation/TwoSum_Presentation.pptx` (17 slides, validated, speaker notes); numbers read from `reports/summary.json` |
| Real screenshots, nothing fabricated | Done, with note | Screenshots are renderings of the running application on Qt's offscreen platform |
| DEMO_GUIDE with all demo cases, script, professor questions | Done | `docs/DEMO_GUIDE.md` |

## Structure, code quality, build (sections 11-13)

| Requirement | Status | Evidence |
|---|---|---|
| Clean modular structure; no empty folders | Done | See README; algorithms, benchmark, testing, exporters (no Qt) separate from `gui/` |
| Modern C++, const-correctness, safe memory, errors handled | Done | No raw owning pointers outside Qt parent ownership; compiled with `-Wall -Wextra -Wpedantic` without warnings; ASan/UBSan clean on the core |
| Windows build: CMake, instructions, build script, run script | **Not verified** | `scripts/build_windows.bat`, `run_windows.bat`, README. Written for MinGW and MSVC kits (with `windeployqt`) but never executed: the development environment is Linux |
| Linux build verified | Done | `scripts/build_linux.sh`; all tests pass |
| Environment inspected, Qt installed, compile errors fixed | Done | Qt 6.4.2 installed via apt; errors fixed during development |

## Final quality assurance (section 14)

| Item | Status |
|---|---|
| Both algorithms correct, edge cases, indices, duplicates, overflow | Done (unit + suite + differential + mutation) |
| GUI navigation, buttons, validation | Done via automated GUI tests; **no human operated the GUI with a mouse** |
| Benchmark measures real time, exactly 5 trials by default, 3+ sizes, averages and speedup correct | Done (unit + GUI tests) |
| Charts use real results; CSV contains real results; reports generated | Done |
| Presentation files and demo instructions exist and match the application | Done |
| No unfinished pages or fake data | Done |
| No major build errors | Done on Linux; Windows not verified |

## Known limitations (also in the report and README)

* Windows build untested (see above). Qt Charts must be installed with Qt on Windows.
* Timings are from one machine (a single-CPU VM here) and vary from run to run; trial-level data are included for that reason.
* Cancelled benchmark runs are not saved as results.
* Cancelling takes effect after the trial in progress; datasets above 100,000 are rejected.
* The Solver page accepts up to 20,000 values.
