# Two Sum Algorithm Analyzer: Technical Report

## Benchmark Methodology

For each dataset size, both algorithms receive identical array and target data. The benchmark uses
`std::chrono::steady_clock`, records five trials per algorithm by default, computes averages and
sample standard deviations, and verifies each returned pair outside the timed region.

Execution order alternates: for odd trial numbers Brute Force runs first, while for even trial
numbers Hash Map runs first. Size-index parity also alternates the starting algorithm. This reduces
systematic cache and scheduling bias while preserving the configured trial count. No results are
fabricated or adjusted.

## Experimental Results

| Dataset size | Brute Force average | Hash Map average | Speedup |
|---:|---:|---:|---:|
| 100 | 2.04 µs | 3.56 µs | 0.57x |
| 1K | 136 µs | 69.5 µs | 1.96x |
| 10K | 13.2 ms | 620 µs | 21.23x |
| 50K | 322 ms | 5.06 ms | 63.58x |
| 100K | 1.30 s | 22.4 ms | 57.99x |

The CSV in `../data/benchmarks/benchmark_results.csv` contains every trial and the reported averages.
The charts in `charts/` use short labels: `100`, `1K`, `10K`, `50K`, and `100K`.

## Verification

The clean MSVC Release build passed two CTest targets: core unit tests and GUI smoke tests.
The LastTest log shows 189 core checks passing and no stale `LastTestsFailed.log`.
