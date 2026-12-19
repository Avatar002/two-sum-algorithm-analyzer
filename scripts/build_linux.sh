#!/usr/bin/env bash
# Builds the application and runs all tests (Ubuntu/Debian shown; any Linux with Qt 6.4+ works).
#   sudo apt install build-essential cmake ninja-build qt6-base-dev qt6-charts-dev
set -euo pipefail
cd "$(dirname "$0")/.."
GEN=()
command -v ninja >/dev/null && GEN=(-G Ninja)
cmake -S . -B build "${GEN[@]}" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
echo
echo "Built:   build/TwoSumAnalyzer"
echo "Run:     ./build/TwoSumAnalyzer"
