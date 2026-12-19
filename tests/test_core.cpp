// Console unit tests for the Qt-free core: algorithms, parser, dataset generator,
// benchmark engine, CSV exporter and the test suite itself.

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <sstream>

#include "algorithms/TwoSum.h"
#include "algorithms/TwoSumTrace.h"
#include "benchmark/Benchmark.h"
#include "benchmark/TimeFormat.h"
#include "data/DatasetGenerator.h"
#include "data/InputParser.h"
#include "exporters/CsvExporter.h"
#include "testing/TestSuite.h"

using namespace twosum;

static int g_checks = 0, g_failures = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        ++g_checks;                                                                    \
        if (!(cond)) {                                                                 \
            ++g_failures;                                                              \
            std::printf("  FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);              \
        }                                                                              \
    } while (0)

static void section(const char* name) { std::printf("[ %s ]\n", name); }

static void testSpecExample() {
    section("specification example");
    const std::vector<Value> a{8, 3, 12, 7, 5};
    const auto bf = solveBruteForce(a, 15);
    CHECK(bf.found && bf.firstValue == 8 && bf.secondValue == 7 && bf.firstIndex == 0 && bf.secondIndex == 3);
    const auto hm = solveHashMap(a, 15);
    CHECK(hm.found && isValidPair(a, 15, hm));
    CHECK(hm.firstIndex == 1 && hm.secondIndex == 2);  // documented: smallest second index
}

static void testRules() {
    section("pair selection rules and edge cases");
    CHECK(!solveBruteForce({}, 0).found && !solveHashMap({}, 0).found);
    CHECK(!solveBruteForce({5}, 10).found && !solveHashMap({5}, 10).found);
    const auto h = solveHashMap({5, 5, 5}, 10);
    CHECK(h.found && h.firstIndex == 0 && h.secondIndex == 1);  // earliest index kept
    const auto b = solveBruteForce({5, 5, 5}, 10);
    CHECK(b.found && b.firstIndex == 0 && b.secondIndex == 1);
    // overflow traps
    const std::vector<Value> t{kMaxValue, 1};
    CHECK(!solveBruteForce(t, kMinValue).found && !solveHashMap(t, kMinValue).found);
    CHECK(solveBruteForce(t, static_cast<Sum>(kMaxValue) + 1).found);
    CHECK(solveHashMap(t, static_cast<Sum>(kMaxValue) + 1).found);
    const std::vector<Value> m{kMinValue, kMinValue};
    CHECK(solveHashMap(m, static_cast<Sum>(kMinValue) * 2).found);
    CHECK(!solveHashMap({kMaxValue}, std::numeric_limits<Sum>::min()).found);
    CHECK(!solveHashMap({kMinValue, 3}, std::numeric_limits<Sum>::max()).found);
    // validity checker rejects bad answers
    TwoSumResult bad;
    bad.found = true; bad.firstIndex = 1; bad.secondIndex = 1; bad.firstValue = 4; bad.secondValue = 4;
    CHECK(!isValidPair({1, 4}, 8, bad));
}

static void testDifferential() {
    section("differential test against the sort + two-pointer oracle (20,000 random cases)");
    std::mt19937 rng(777);
    std::size_t mismatches = 0;
    for (int k = 0; k < 20000; ++k) {
        const std::size_t n = rng() % 30;
        const int kind = static_cast<int>(rng() % 3);
        const Value lo = kind == 0 ? -5 : (kind == 1 ? -300 : kMinValue);
        const Value hi = kind == 0 ? 5 : (kind == 1 ? 300 : kMaxValue);
        const auto v = generateRandomValues(n, rng(), lo, hi);
        const Sum target = (rng() % 2 && n >= 2) ? static_cast<Sum>(v[rng() % n]) + v[rng() % n] : static_cast<Sum>(rng() % 21) - 10;
        const bool expected = oracleHasSolution(v, target);
        const auto bf = solveBruteForce(v, target);
        const auto hm = solveHashMap(v, target);
        if (bf.found != expected || hm.found != expected) ++mismatches;
        else if (expected && (!isValidPair(v, target, bf) || !isValidPair(v, target, hm))) ++mismatches;
    }
    CHECK(mismatches == 0);
}

static void testTraces() {
    section("traces agree with the algorithms");
    for (const auto& tc : predefinedTestCases()) {
        const auto tb = traceBruteForce(tc.values, tc.target);
        const auto th = traceHashMap(tc.values, tc.target);
        const auto b = solveBruteForce(tc.values, tc.target);
        const auto h = solveHashMap(tc.values, tc.target);
        const bool sameB = tb.result.found == b.found && (!b.found || (tb.result.firstIndex == b.firstIndex && tb.result.secondIndex == b.secondIndex));
        const bool sameH = th.result.found == h.found && (!h.found || (th.result.firstIndex == h.firstIndex && th.result.secondIndex == h.secondIndex));
        CHECK(sameB);
        CHECK(sameH);
    }
}

static void testParser() {
    section("input parser");
    auto p = parseValueList("8, 3 12;7\n5");
    CHECK(p.ok && p.values.size() == 5 && p.values[2] == 12);
    p = parseValueList("[1, -2, +3]");
    CHECK(p.ok && p.values.size() == 3 && p.values[1] == -2 && p.values[2] == 3);
    p = parseValueList("[]");
    CHECK(p.ok && p.values.empty());
    CHECK(!parseValueList("").ok);
    CHECK(!parseValueList("   ").ok);
    CHECK(!parseValueList("1, two, 3").ok);
    CHECK(!parseValueList("1.5, 2").ok);
    CHECK(!parseValueList("[1, 2").ok);
    CHECK(!parseValueList("[1,[2]]").ok);
    CHECK(parseValueList("2147483647 -2147483648").ok);
    CHECK(!parseValueList("2147483648").ok);
    CHECK(!parseValueList("-2147483649").ok);
    CHECK(!parseValueList("99999999999999999999999").ok);
    CHECK(!parseValueList("1 2 3", 2).ok);
    // Arabic-Indic digits, Arabic comma and Unicode minus
    p = parseValueList("\xD9\xA1\xD9\xA2\xD8\x8C \xE2\x88\x92\xD9\xA5");
    CHECK(p.ok && p.values.size() == 2 && p.values[0] == 12 && p.values[1] == -5);
    auto t = parseTarget(" -42 ");
    CHECK(t.ok && t.target == -42);
    CHECK(parseTarget("9223372036854775807").ok);
    CHECK(parseTarget("-9223372036854775808").ok && parseTarget("-9223372036854775808").target == std::numeric_limits<Sum>::min());
    CHECK(!parseTarget("9223372036854775808").ok);
    CHECK(!parseTarget("abc").ok);
    CHECK(!parseTarget("").ok);
    CHECK(formatWithSeparators(-1234567) == "-1,234,567" && formatWithSeparators(12) == "12");
}

static void testSizeList() {
    section("size list parser");
    auto r = parseSizeList("1000, 100 10000;100");
    CHECK(r.ok && r.sizes == std::vector<std::size_t>({100, 1000, 10000}));
    CHECK(parseSizeList("1_000").ok && parseSizeList("1_000").sizes[0] == 1000);
    CHECK(!parseSizeList("").ok);
    CHECK(!parseSizeList("1").ok);
    CHECK(!parseSizeList("100001").ok);
    CHECK(!parseSizeList("abc").ok);
    CHECK(!parseSizeList("-5").ok);
    TwoSumResult res;
    const double ns = measureOnce(Algorithm::HashMap, {1, 2, 3}, 5, res);
    CHECK(ns >= 0 && res.found && res.firstIndex == 1 && res.secondIndex == 2);
}

static void testDataset() {
    section("dataset generator");
    const auto a = generateBenchmarkDataset(1000, 42, SolutionPlacement::End);
    const auto b = generateBenchmarkDataset(1000, 42, SolutionPlacement::End);
    CHECK(a.values == b.values && a.target == b.target);  // reproducible
    CHECK(a.values.size() == 1000 && a.solutionFirst == 998 && a.solutionSecond == 999);
    CHECK(a.target == static_cast<Sum>(a.values[998]) + a.values[999]);
    CHECK(a.uniquePair && countPairs(a.values, a.target, 5) == 1);
    CHECK(generateBenchmarkDataset(1000, 43, SolutionPlacement::End).values != a.values);
    const auto s = generateBenchmarkDataset(500, 1, SolutionPlacement::Start);
    CHECK(s.solutionFirst == 0 && s.solutionSecond == 1);
    const auto m = generateBenchmarkDataset(500, 1, SolutionPlacement::Middle);
    CHECK(m.solutionFirst == 249 && m.solutionSecond == 250);
    for (auto n : {2u, 3u, 100u, 10000u}) {
        const auto d = generateBenchmarkDataset(n, 9, SolutionPlacement::End);
        CHECK(solveBruteForce(d.values, d.target).found && solveHashMap(d.values, d.target).found);
    }
    // the worst case really is the worst case: Brute Force finds exactly the planted pair
    const auto bf = solveBruteForce(a.values, a.target);
    CHECK(bf.firstIndex == 998 && bf.secondIndex == 999);
    // the full 32-bit range produces targets that do not fit in 32 bits for some seeds
    bool sawWide = false;
    for (std::uint32_t seed = 0; seed < 50 && !sawWide; ++seed) {
        const auto d = generateBenchmarkDataset(10, seed, SolutionPlacement::End);
        sawWide = d.target > kMaxValue || d.target < kMinValue;
    }
    CHECK(sawWide);
    bool threw = false;
    try { generateBenchmarkDataset(1, 1, SolutionPlacement::End); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);
}

static void testStatsAndFormat() {
    section("statistics and formatting");
    const auto s = computeStats({10, 20, 30, 40, 50});
    CHECK(s.average == 30 && s.median == 30 && s.min == 10 && s.max == 50);
    CHECK(std::abs(s.stddev - 15.8113883) < 1e-4);
    CHECK(computeStats({4, 8}).median == 6);
    CHECK(computeStats({}).average == 0);
    CHECK(formatDuration(412) == "412 ns");
    CHECK(formatDuration(3520) == "3.52 \xC2\xB5s");
    CHECK(formatDuration(1.84e6) == "1.84 ms");
    CHECK(formatDuration(2.31e9) == "2.31 s");
    CHECK(formatNumber(1.5, 3) == "1.500");
}

static void testBenchmark() {
    section("benchmark engine");
    BenchmarkConfig cfg;
    cfg.sizes = {100, 1000, 3000};
    int progressCalls = 0, sizeCalls = 0;
    std::vector<Algorithm> executionOrder;
    std::vector<int> executionTrial;
    BenchmarkCallbacks cb;
    cb.onProgress = [&](const BenchmarkProgress& p) {
        ++progressCalls;
        if (p.trial > 0 && p.datasetSize == 100) {
            executionOrder.push_back(p.algorithm);
            executionTrial.push_back(p.trial);
        }
    };
    cb.onSizeDone = [&](const SizeBenchmark&) { ++sizeCalls; };
    std::atomic<bool> cancel{false};
    const auto r = runBenchmark(cfg, cb, cancel);
    CHECK(!r.cancelled && r.sizes.size() == 3);
    CHECK(sizeCalls == 3);
    CHECK(progressCalls >= 3 * 10);
    CHECK(r.allResultsValid());
    CHECK(cfg.repetitions == 5);  // default is the required five trials
    for (const auto& sb : r.sizes) {
        CHECK(sb.bruteForce.trialsNs.size() == 5 && sb.hashMap.trialsNs.size() == 5);
        double sum = 0;
        for (double v : sb.bruteForce.trialsNs) { sum += v; CHECK(v > 0); }
        CHECK(std::abs(sb.bruteForce.stats.average - sum / 5.0) < 1e-6);
        CHECK(std::abs(sb.speedup - sb.bruteForce.stats.average / sb.hashMap.stats.average) < 1e-9);
        CHECK(sb.uniquePair);
        CHECK(sb.bruteForce.result.firstIndex == sb.plantedFirst && sb.hashMap.result.secondIndex == sb.plantedSecond);
    }
    CHECK(r.timerResolutionNs > 0);
    CHECK(executionOrder.size() == 10);
    CHECK(executionOrder[0] == Algorithm::BruteForce);
    CHECK(executionOrder[1] == Algorithm::HashMap);
    CHECK(executionOrder[2] == Algorithm::HashMap);
    CHECK(executionOrder[3] == Algorithm::BruteForce);
    CHECK(r.sizes[2].bruteForce.stats.average > r.sizes[0].bruteForce.stats.average);  // O(n^2) grows
    // cancellation before start
    std::atomic<bool> stop{true};
    const auto c = runBenchmark(cfg, {}, stop);
    CHECK(c.cancelled && c.sizes.empty());
    // cancellation during the run
    std::atomic<bool> midStop{false};
    BenchmarkCallbacks cb2;
    cb2.onProgress = [&](const BenchmarkProgress& p) { if (p.stepsDone >= 3) midStop = true; };
    const auto m = runBenchmark(cfg, cb2, midStop);
    CHECK(m.cancelled && m.sizes.size() < 3);
    // validation
    BenchmarkConfig bad;
    bad.sizes = {};
    CHECK(!validateConfig(bad).empty());
    bad.sizes = {1};
    CHECK(!validateConfig(bad).empty());
    bad.sizes = {100}; bad.repetitions = 0;
    CHECK(!validateConfig(bad).empty());
    CHECK(validateConfig(cfg).empty());
    // warm-up does not add recorded trials
    BenchmarkConfig w; w.sizes = {200}; w.warmup = true;
    CHECK(runBenchmark(w, {}, cancel).sizes[0].hashMap.trialsNs.size() == 5);
}

static void testCsv() {
    section("CSV exporter");
    CHECK(csvEscape("plain", ',') == "plain");
    CHECK(csvEscape("a,b", ',') == "\"a,b\"");
    CHECK(csvEscape("say \"hi\"", ',') == "\"say \"\"hi\"\"\"");
    CHECK(csvEscape("a;b", ',') == "a;b" && csvEscape("a;b", ';') == "\"a;b\"");
    BenchmarkConfig cfg; cfg.sizes = {100, 500};
    std::atomic<bool> cancel{false};
    const auto r = runBenchmark(cfg, {}, cancel);
    CsvOptions o;
    const std::string csv = benchmarkToCsv(r, o);
    std::istringstream in(csv);
    std::string line;
    int lines = 0;
    while (std::getline(in, line)) ++lines;
    CHECK(lines == 1 + 2 * 2);
    CHECK(csv.rfind("Dataset Size,Algorithm,Trial 1,Trial 2,Trial 3,Trial 4,Trial 5,Average Time,Time Unit,Speedup", 0) == 0);
    CHECK(csv.find("Brute Force") != std::string::npos && csv.find("Hash Map") != std::string::npos);
    // the exported average equals the measured average
    const std::string expectedAvg = formatNumber(r.sizes[0].bruteForce.stats.average, 3);
    CHECK(csv.find(expectedAvg) != std::string::npos);
    CsvOptions o2; o2.delimiter = ';'; o2.utf8Bom = true; o2.unit = TimeUnit::Microseconds; o2.decimals = 2;
    const std::string csv2 = benchmarkToCsv(r, o2);
    CHECK(csv2.rfind("\xEF\xBB\xBF" "Dataset Size;Algorithm;", 0) == 0);
    CHECK(csv2.find("\xC2\xB5s") != std::string::npos);
    // 10 repetitions -> 10 trial columns
    BenchmarkConfig many; many.sizes = {100}; many.repetitions = 10;
    const std::string csv3 = benchmarkToCsv(runBenchmark(many, {}, cancel), o);
    CHECK(csv3.find("Trial 10") != std::string::npos);
}

static void testSuite() {
    section("built-in test suite");
    const auto s = runTestSuite(500, 12345);
    CHECK(s.total == predefinedTestCases().size() + 500);
    CHECK(s.allPassed() && s.failed == 0 && s.passed == s.total);
    CHECK(s.passPercent == 100.0 && s.overallStatus() == "PASSED");
    // the suite must be able to fail: feed it a wrong expectation
    TestCase wrong; wrong.name = "wrong"; wrong.values = {1, 2}; wrong.target = 3; wrong.expectedFound = false;
    CHECK(!evaluateTest(wrong).passed);
    CHECK(TestSummary{}.overallStatus() == "NOT RUN");
    std::printf("  suite: %zu total, %zu passed\n", s.total, s.passed);
}

int main() {
    testSpecExample();
    testRules();
    testDifferential();
    testTraces();
    testParser();
    testSizeList();
    testDataset();
    testStatsAndFormat();
    testBenchmark();
    testCsv();
    testSuite();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
