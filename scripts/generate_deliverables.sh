#!/usr/bin/env bash
# Re-creates the report, CSV, screenshots and presentation from a fresh real run of the application.
# Needs the built application (scripts/build_linux.sh) and, for the deck, node + pptxgenjs.
set -euo pipefail
cd "$(dirname "$0")/.."
APP=./build/TwoSumAnalyzer
export QT_QPA_PLATFORM=offscreen
rm -rf reports/* docs/screenshots
mkdir -p docs/screenshots data/benchmarks
$APP --auto-report reports --screenshots docs/screenshots --csv data/benchmarks/benchmark_results.csv --sizes "100,1000,10000,50000,100000"
cp data/benchmarks/benchmark_results.csv reports/
python3 - <<'PY'
from PIL import Image
import shutil, glob, os
S, O = "docs/screenshots/", "presentation/assets/"
os.makedirs(O, exist_ok=True)
for name, out, box in [("02_solver.png", "gui_solver.png", (236, 0, 1360, 880)), ("04_benchmark_lab.png", "gui_benchmark.png", (236, 0, 1360, 880)),
                       ("06_reports.png", "gui_reports.png", (160, 0, 1360, 1100)), ("01_overview.png", "gui_overview.png", (236, 0, 1360, 1100)),
                       ("05_test_cases.png", "gui_tests.png", (236, 0, 1360, 880))]:
    Image.open(S + name).convert("RGB").crop(box).save(O + out)
for f in glob.glob("reports/charts/*.png"):
    shutil.copy(f, O)
PY
node scripts/make_presentation.js
