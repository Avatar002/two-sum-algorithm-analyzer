# Demo guide

A 12 to 15 minute demonstration. Everything below can be done with the application as delivered; expected outputs are given so you can check them.
Timing numbers will differ on your machine: the ones in this guide are from the author's run and are only there so you know what *kind* of result to expect.

## 0. Before the demo (2 minutes)

1. Build in **Release** mode (default) and start the application (`scripts\run_windows.bat` or `./build/TwoSumAnalyzer`).
2. Close other heavy programs and plug the laptop in. Benchmarks are sensitive to background load.
3. Open **Settings** and check the defaults: *Trials per algorithm* = **5**, *Dataset sizes* = **100, 1000, 10000**, *Solution position* = End (worst case for Brute Force).
4. Have `docs/screenshots`, `reports/Technical_Report.pdf` and `presentation/TwoSum_Presentation.pptx` ready as a fallback if something goes wrong.

## 1. Overview page (1 minute)

* Point out the two algorithm cards and their complexity tiles: Brute Force O(n²) time, O(1) space; Hash Map O(n) time, O(n) space.
* Notice that **Latest benchmark** and **Testing summary** say *nothing has been run yet*. The application never shows invented numbers.

## 2. Two Sum Solver (4 minutes)

Open **Two Sum Solver**. The *Algorithm* choice is **Run both and compare**. Use the **Example datasets** list (each entry fills the fields and solves) or type the values yourself.

| Demo case | Array | Target | Brute Force | Hash Map |
|---|---|---|---|---|
| **Normal example** | `8, 3, 12, 7, 5` | `15` | 8 + 7, indices **0, 3** | 3 + 12, indices **1, 2** |
| **Duplicate numbers** | `3, 3, 4, 7` | `6` | 3 + 3, indices 0, 1 | 3 + 3, indices 0, 1 |
| **Negative numbers** | `-3, 4, 3, 90` | `0` | -3 + 3, indices 0, 2 | -3 + 3, indices 0, 2 |
| **No solution** | `1, 2, 3, 4` | `100` | No Solution Found | No Solution Found |
| Overflow (optional) | `2147483647, 2147483647, 5` | `4294967294` | Solution Found (indices 0, 1) | Solution Found (indices 0, 1) |
| Overflow trap (optional) | `2147483647, 1` | `-2147483648` | No Solution Found | No Solution Found |

Things to say and show:

* In the normal example the two algorithms return **different but both valid pairs**. The line under the cards explains why: Brute Force returns the pair with the smallest *first* index; Hash Map returns the first pair *completed* while scanning (smallest *second* index). The tests therefore check validity, not identical indices.
* The matching cells are highlighted in the algorithm colour (amber = Brute Force, teal = Hash Map).
* Tick **Show step-by-step trace**: it lists every pair checked by Brute Force and the hash-map contents at each step for Hash Map.
* **Run both** shows both execution times. Say that these are single runs and only indicative (the note under the cards says so); the Benchmark Lab does the real measurement.
* **Validation:** type `1, abc, 3` with target `4` and press Solve: a red message names the invalid value. Try `99999999999` to see the 32-bit range message, and `4.5` as target.
  Spaces, commas, newlines and `[ ]` brackets are all accepted.
* Press **Clear** to reset.

## 3. Algorithm Comparison (1 minute)

Show the pseudocode, the comparison table, the two flowcharts (nested loop on the left, single loop with a lookup on the right) and the **worked example** whose traces are produced by the real code.

## 4. Test Cases (1 minute)

1. Open **Test Cases**: it says no tests have been run yet.
2. Press **Run All Tests**. Expected: **Total 528, Passed 528, Failed 0, 100.0 %, PASSED** (28 predefined edge cases + 500 seeded random cases).
3. Scroll through the table: empty array, single element, duplicates, negatives, zero, negative target, multiple pairs, no solution, `INT_MAX` / `INT_MIN` boundaries, the overflow trap. Each row shows the expected result, both algorithm results and PASS/FAIL.
4. Use the *Show* filter (e.g. *Predefined edge cases*). Hover the Status column for the reason when a test fails (none should).

## 5. Benchmark Lab (3 minutes)

1. Open **Benchmark Lab**. Leave sizes `100, 1000, 10000` and **Trials per algorithm = 5**.
2. Press **Start Benchmark**. The progress bar and status line update, the window stays responsive, and rows appear as each dataset size completes. (You can press **Cancel** in a rehearsal; a cancelled run is not saved.)
3. When finished, show the table: every one of the 5 trials of each algorithm, the average and the speedup. Example of the kind of result to expect (author's machine, **yours will differ**):

| n | Brute Force avg | Hash Map avg | Speedup |
|---:|---:|---:|---:|
| 100 | 2.04 µs | 3.56 µs | 0.57x |
| 1,000 | 136 µs | 69.5 µs | 1.96x |
| 10,000 | 13.2 ms | 620 µs | 21.23x |

4. Explain what the numbers say:
   * **n = 100:** Hash Map can be *slower* (speedup below 1): for tiny inputs hashing and allocation cost more than a few thousand comparisons. Note that the first Hash Map trial is often the slowest (cold start).
   * **n = 10,000:** Brute Force does about 50 million pair checks; Hash Map does 10,000 lookups. The gap is already large.
   * Growth: from 1,000 to 10,000 (×10) Brute Force should grow by about ×100 and Hash Map by about ×10. This is checked in the **Algorithm Comparison** page, section *Theory versus measurement*.
5. Optional: use the preset **+ 50,000** or **+ 100,000** to show the gap widening (Brute Force needs seconds at 100,000).

## 6. Reports, charts and CSV (2 minutes)

1. Open **Reports**. Show the summary table and the four charts:
   * *Execution time per trial* (choose another dataset size in the drop-down),
   * *Execution time vs dataset size* (log-log: Brute Force is steeper),
   * *Average execution time comparison*,
   * *Speedup* (the bar goes below 1× if Hash Map was slower).
   Hover over a bar or point for the exact time. Say that time axes are **logarithmic** (each gridline is 10× the previous one) and labelled in real units.
2. Press **Export CSV**, choose a location and open the file: two rows per dataset size, all trials, average, unit, speedup. These are the measured values, nothing else.
3. Press **Generate Report**: it creates a folder with `Technical_Report.md`, `Technical_Report.pdf`, `summary.json` and `charts/`. Open the PDF to show section 17 (tables) and 19 (analysis).

## 7. Closing (30 seconds)

Switch the theme in **Settings** to show it applies immediately; mention that trials, sizes and CSV format are configurable and persist.

## Presentation script (about 4 minutes, matches the slides)

> *Slide 1-3.* "Two Sum asks for two different elements of an array that add up to a target. I implemented two solutions and a Qt desktop application around them: Brute Force, which tries every pair and is quadratic, and a Hash Map version that scans once and is linear on average. The goal is to see whether measurements really follow the theory."
>
> *Slide 4-7.* "For `8, 3, 12, 7, 5` and target 15, both 8 + 7 and 3 + 12 are correct. Brute Force returns the first pair in loop order, Hash Map the first pair its scan completes. All arithmetic is done in 64 bits, so even `INT_MAX + INT_MAX` cannot overflow."
>
> *Slide 8-9.* "In theory Brute Force needs n(n-1)/2 checks and no extra memory; Hash Map needs n lookups and O(n) memory. The core has no Qt dependency; the benchmark runs on its own thread."
>
> *Slide 10-11.* "The built-in suite runs 528 tests against an independent reference, and all pass. I also injected two deliberate bugs, an overflow bug and an element-reuse bug, to confirm that the tests really catch them."
>
> *Slide 12-15.* "Each size is measured five times per algorithm on the same data, timing only the algorithm call. Here are the real results. For tiny inputs the hash map has no advantage. For large inputs it wins by a factor that keeps growing, and the growth factors match n-squared versus n."
>
> *Slide 16-17.* "Big-O tells us how time scales, not how long a run takes. The price of the hash map's speed is memory. Thank you, I will now show the application."

## Likely professor questions and answers

**Why do the two algorithms return different indices for the same input?**
When several pairs are valid, each algorithm has its own deterministic rule: Brute Force returns the first pair in loop order (smallest first index), Hash Map returns the first pair its left-to-right scan completes (smallest second index). Both are correct, so the tests check that each returned pair is valid, not that the indices are identical.

**Why is the Hash Map slower for 100 elements?**
Big-O ignores constant factors. Inserting into `std::unordered_map` allocates memory and computes hashes; for 100 elements the 5,000 simple comparisons of Brute Force are cheaper. The crossover appears between a few hundred and a few thousand elements on typical machines.

**Does the benchmark prove O(n²) and O(n)?**
It supports them. The Comparison page shows measured growth between sizes next to the predicted growth (k² and k). Exact agreement is not expected: caches, memory allocation and timer noise matter, and five trials are not a statistical proof.

**How do you stop the compiler from optimising the benchmark away?**
The algorithm lives in a separate translation unit built without link-time optimisation, the result is consumed after the clock stops, and an inline-assembly/compiler barrier forces the result and the input to be treated as used. Both algorithms get identical data.

**Why `steady_clock` and not `system_clock`?**
`steady_clock` is monotonic: it never jumps when the system time is adjusted, which is what interval timing needs. The application also estimates the timer resolution and marks trials shorter than ten times that resolution as low precision.

**What about integer overflow?**
Elements are 32-bit; sums, targets and complements are 64-bit. A test checks that `INT_MAX + 1` is not treated as `INT_MIN`, and another that two `INT_MAX` values form the target 4,294,967,294. Before a complement is looked up it is checked against the 32-bit range.

**How are duplicates handled?**
Brute Force pairs different positions (`j > i`), so equal values at two positions work. Hash Map looks up the complement *before* inserting the current value, so an element never matches itself, and it keeps the earliest index of a value.

**What is the worst case of the Hash Map?**
If many keys collide, a hash operation degrades to O(n) and the algorithm to O(n²). With 32-bit integer keys and the standard hash this is not expected on ordinary data; the benchmark data are uniform random values.

**Why is the solution at the end of the array in the benchmark?**
That is the worst case for Brute Force: it must examine every pair. The position can be changed in Settings or the Benchmark Lab (Start / Middle / End) to show how strongly Brute Force depends on it while Hash Map barely does.

**Why exactly five trials? Why not more?**
Five is the required university default; you can change it (1 to 50). Five trials show the variation without taking long, but they are not a confidence interval. The report lists every trial, plus average, median, min, max and standard deviation.

**Why does the first trial sometimes look slower?**
Cold caches, page faults and memory allocation on first use. Warm-up is off by default so that exactly five executions are recorded; it can be enabled in Settings.

**How do you know the tests themselves are right?**
Random cases are compared with an independent reference (sort plus two pointers, sharing no code with either algorithm), and I injected two deliberate bugs to confirm the tests fail when they should.

**Is the GUI responsive during the benchmark? Is it thread-safe?**
The benchmark runs on a `QThread` worker that never touches widgets; it reports progress by queued signals. Cancel is an atomic flag checked between trials, and the thread is stopped before results are published.

**What are the limitations?**
One machine and OS, background noise, five trials, one data distribution, sizes up to 100,000. Section 21 of the report lists them. The Windows build scripts were written but not executed in the development environment, which was Linux.
