// Builds presentation/TwoSum_Presentation.pptx from the REAL results written by the application
// (reports/summary.json, reports/charts/*.png, docs/screenshots/*.png).
//
//   node scripts/make_presentation.js
//
// Requires pptxgenjs. In the authoring environment the Office helper "applyTheme" is used to
// write the theme colours into the file; it is optional (the deck still opens without it).

const fs = require("fs");
const path = require("path");
const pptxgen = require("pptxgenjs");

const ROOT = path.resolve(__dirname, "..");
const summary = JSON.parse(fs.readFileSync(path.join(ROOT, "reports", "summary.json"), "utf8"));
const bench = summary.benchmark;
const tests = summary.tests;
const A = (f) => path.join(ROOT, "presentation", "assets", f);

// ---- formatting (same rules as the C++ formatDuration) ---------------------------------
function fmt(ns) {
  let v = ns, unit = "ns";
  if (ns >= 1e9) { v = ns / 1e9; unit = "s"; }
  else if (ns >= 1e6) { v = ns / 1e6; unit = "ms"; }
  else if (ns >= 1e3) { v = ns / 1e3; unit = "\u00B5s"; }
  const d = v >= 100 ? 0 : v >= 10 ? 1 : 2;
  return v.toFixed(d) + " " + unit;
}
const num = (n) => n.toLocaleString("en-US");
const sx = (v) => v.toFixed(v >= 100 ? 0 : 2) + "\u00D7";

const sizes = bench.sizes;
const first = sizes[0], last = sizes[sizes.length - 1];

// ---- theme (dark charcoal, matching the application) -----------------------------------
const THEME = {
  name: "TwoSum Charcoal",
  headFontFace: "Segoe UI Semibold",
  bodyFontFace: "Segoe UI",
  colors: {
    dk1: "E6E9EE", lt1: "14161A",   // dark deck: "text" is light, "background" is dark
    dk2: "98A1AE", lt2: "1A1D22",   // muted text, card surface
    accent1: "45B7A8",              // Hash Map (teal)
    accent2: "E5A64B",              // Brute Force (amber)
    accent3: "2A3038",              // borders / panels
    accent4: "52BD83", accent5: "EA6F64", accent6: "5D6571",
    hlink: "45B7A8", folHlink: "98A1AE",
  },
};
const HEX = { text: "E6E9EE", muted: "98A1AE", bg: "14161A", card: "1A1D22", panel: "2A3038", teal: "45B7A8", amber: "E5A64B", green: "52BD83", red: "EA6F64" };

const pres = new pptxgen();
pres.layout = "LAYOUT_WIDE"; // 13.333 x 7.5 in
pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
pres.title = "Two Sum Algorithm Analyzer";
pres.subject = "Brute Force versus Hash Map: theory and measurement";
const C = pres.SchemeColor;

pres.defineSlideMaster({
  title: "TITLE_SLIDE",
  background: { color: HEX.bg },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.8, y: 2.2, w: 8.2, h: 1.6, fontSize: 46, bold: true, color: C.text1, align: "left", valign: "bottom", margin: 0 }, text: "" } },
    { placeholder: { options: { name: "body", type: "body", x: 0.8, y: 4.0, w: 8.0, h: 1.2, fontSize: 20, color: C.text2, align: "left", valign: "top", margin: 0 }, text: "" } },
  ],
});
pres.defineSlideMaster({
  title: "CONTENT",
  background: { color: HEX.bg },
  slideNumber: { x: 12.3, y: 7.0, w: 0.5, h: 0.3, color: HEX.muted, fontSize: 10, align: "right" },
  objects: [
    { placeholder: { options: { name: "title", type: "title", x: 0.6, y: 0.35, w: 12.1, h: 0.85, fontSize: 30, bold: true, color: C.text1, align: "left", valign: "middle", margin: 0 }, text: "" } },
    { text: { text: "Two Sum Algorithm Analyzer", options: { x: 0.6, y: 7.0, w: 6, h: 0.3, fontSize: 10, color: HEX.muted, margin: 0 } } },
  ],
});

function card(slide, x, y, w, h, name) {
  slide.addShape(pres.ShapeType.roundRect, { x, y, w, h, rectRadius: 0.08, fill: { color: C.background2 }, line: { color: C.accent3, width: 1 }, objectName: name });
}
function text(slide, t, o) {
  slide.addText(t, Object.assign({ isTextBox: true, margin: 0, color: C.text1, fontSize: 16, valign: "top" }, o));
}
function content(title, section, notes) {
  const s = pres.addSlide({ masterName: "CONTENT", sectionTitle: section });
  s.addText(title, { placeholder: "title" });
  if (notes) s.addNotes(notes);
  return s;
}
function bullets(slide, items, o) {
  const runs = items.map((t, i) => ({ text: t, options: { bullet: { indent: 16 }, breakLine: i < items.length - 1, paraSpaceAfter: 8 } }));
  text(slide, runs, Object.assign({ fontSize: 16 }, o));
}
function stat(slide, x, y, w, big, label, color, name) {
  card(slide, x, y, w, 1.25, name + "-card");
  text(slide, big, { x: x + 0.2, y: y + 0.12, w: w - 0.4, h: 0.65, fontSize: 30, bold: true, color: color || C.text1, objectName: name + "-value" });
  text(slide, label, { x: x + 0.2, y: y + 0.78, w: w - 0.4, h: 0.35, fontSize: 12, color: C.text2, objectName: name + "-label" });
}
function logo(slide, x, y, s) {
  slide.addShape(pres.ShapeType.roundRect, { x: x + 0.22 * s, y: y + 0.30 * s, w: 0.20 * s, h: 0.50 * s, rectRadius: 0.03 * s, fill: { color: C.accent2 }, line: { color: C.accent2, width: 0 }, objectName: "logo-bar-n2" });
  slide.addShape(pres.ShapeType.roundRect, { x: x + 0.58 * s, y: y + 0.64 * s, w: 0.20 * s, h: 0.16 * s, rectRadius: 0.03 * s, fill: { color: C.accent1 }, line: { color: C.accent1, width: 0 }, objectName: "logo-bar-n" });
  slide.addShape(pres.ShapeType.rect, { x: x + 0.15 * s, y: y + 0.84 * s, w: 0.70 * s, h: 0.02 * s, fill: { color: C.text2 }, line: { color: C.text2, width: 0 }, objectName: "logo-baseline" });
}

// =========================================================================================
// 1. Title
pres.addSection({ title: "Introduction" });
{
  const s = pres.addSlide({ masterName: "TITLE_SLIDE", sectionTitle: "Introduction" });
  s.addText("Two Sum Algorithm Analyzer", { placeholder: "title" });
  s.addText("Brute Force O(n\u00B2) versus Hash Map O(n): theory and measured execution time", { placeholder: "body" });
  logo(s, 9.6, 2.0, 3.0);
  text(s, "C++17  \u00B7  Qt 6  \u00B7  desktop application with tests, benchmarks, charts, CSV export and report", { x: 0.8, y: 6.5, w: 11, h: 0.4, fontSize: 14, color: C.text2, objectName: "title-footer" });
  s.addNotes("Introduce the project: a desktop application that solves the Two Sum problem with two algorithms and compares their theoretical complexity with real measurements. Everything shown today comes from the application itself.");
}

// 2. Introduction / objectives
{
  const s = content("Project introduction", "Introduction",
    "The goal is educational: show the difference between theoretical time complexity and experimentally measured execution time. The application contains the algorithms, correctness tests, a benchmark engine, charts, CSV export and a generated report.");
  bullets(s, [
    "Goal: show how algorithm choice changes running time, by theory and by experiment.",
    "Two independent solutions: nested-loop Brute Force and one-pass Hash Map (std::unordered_map).",
    "Correctness first: edge cases, overflow-safe 64-bit arithmetic, independent reference.",
    "Real benchmark: steady_clock, identical data for both algorithms, 5 trials each by default.",
    "Everything in one Qt 6 desktop application: solver, tests, benchmark lab, charts, CSV, report.",
  ], { x: 0.6, y: 1.5, w: 7.3, h: 4.6, fontSize: 17, objectName: "intro-bullets" });
  stat(s, 8.5, 1.5, 2.1, "2", "algorithms", C.accent1, "stat-alg");
  stat(s, 10.75, 1.5, 2.1, String(tests.total), "automated tests", C.accent4, "stat-tests");
  stat(s, 8.5, 3.0, 2.1, String(bench.repetitions), "trials per algorithm", C.accent2, "stat-trials");
  stat(s, 10.75, 3.0, 2.1, String(sizes.length), "dataset sizes", C.accent1, "stat-sizes");
  card(s, 8.5, 4.5, 4.35, 1.5, "tech-card");
  text(s, [{ text: "Stack", options: { bold: true, breakLine: true } }, { text: "C++17, Qt 6 Widgets + Charts, CMake, QThread worker for benchmarks, std::chrono::steady_clock", options: { color: C.text2, fontSize: 13 } }],
    { x: 8.7, y: 4.65, w: 3.95, h: 1.2, fontSize: 15, objectName: "tech-text" });
}

// 3. Problem statement
{
  const s = content("Problem statement", "Introduction",
    "Given an integer array and a target, find two different elements whose sum equals the target. Equal values at two different positions are allowed; reusing one position is not. If no pair exists, the answer is No Solution Found.");
  card(s, 0.6, 1.5, 6.0, 4.7, "problem-card");
  text(s, [
    { text: "Input", options: { bold: true, color: C.accent1, breakLine: true } },
    { text: "an array nums of n integers and an integer target", options: { breakLine: true, paraSpaceAfter: 14 } },
    { text: "Output", options: { bold: true, color: C.accent1, breakLine: true } },
    { text: "two different indices i \u2260 j with nums[i] + nums[j] = target, plus both values", options: { breakLine: true, paraSpaceAfter: 14 } },
    { text: "otherwise: \u201CNo Solution Found\u201D", options: { breakLine: true, paraSpaceAfter: 14 } },
    { text: "Rules", options: { bold: true, color: C.accent1, breakLine: true } },
    { text: "an element is never paired with itself; duplicates, negatives, zero and the 32-bit extremes must work", options: {} },
  ], { x: 0.9, y: 1.8, w: 5.4, h: 4.1, fontSize: 19, objectName: "problem-text" });
  card(s, 7.0, 1.5, 5.75, 4.7, "why-card");
  text(s, "Why it is a good experiment", { x: 7.3, y: 1.75, w: 5.2, h: 0.4, fontSize: 18, bold: true, objectName: "why-title" });
  bullets(s, [
    "Obvious solution: try every pair, n(n-1)/2 checks.",
    "Better solution: remember what was seen, one lookup per element.",
    "Same input, same answer, very different growth of the running time.",
    "Small enough to implement and verify completely, rich enough to measure.",
  ], { x: 7.3, y: 2.3, w: 5.2, h: 3.7, fontSize: 18, objectName: "why-bullets" });
}

// 4. Example input / output (array drawn with shapes)
{
  const s = content("Example input and output", "Introduction",
    "For the array 8, 3, 12, 7, 5 and target 15 there are two valid pairs. Brute Force returns the pair with the smallest first index, 8 and 7 at indices 0 and 3. The Hash Map scan completes the pair 3 and 12 first. Both are correct; the application verifies validity rather than identical indices.");
  const vals = [8, 3, 12, 7, 5];
  const marks = { 0: C.accent2, 3: C.accent2, 1: C.accent1, 2: C.accent1 };
  text(s, "nums = [8, 3, 12, 7, 5]     target = 15", { x: 0.6, y: 1.45, w: 8, h: 0.4, fontSize: 18, fontFace: "Consolas", color: C.text2, objectName: "example-header" });
  vals.forEach((v, i) => {
    const x = 0.6 + i * 1.25;
    const m = marks[i];
    s.addShape(pres.ShapeType.roundRect, { x, y: 2.05, w: 1.1, h: 0.95, rectRadius: 0.08, fill: { color: C.background2 }, line: { color: m || C.accent3, width: m ? 2.5 : 1 }, objectName: "cell-" + i });
    text(s, String(v), { x, y: 2.05, w: 1.1, h: 0.95, align: "center", valign: "middle", fontSize: 26, bold: true, fontFace: "Consolas", objectName: "cell-text-" + i });
    text(s, "index " + i, { x, y: 3.05, w: 1.1, h: 0.3, align: "center", fontSize: 11, color: C.text2, objectName: "cell-index-" + i });
  });
  card(s, 0.6, 3.7, 3.1, 2.4, "bf-result-card");
  text(s, [{ text: "Brute Force", options: { bold: true, color: C.accent2, fontSize: 18, breakLine: true } }, { text: "8 + 7 = 15", options: { fontFace: "Consolas", fontSize: 22, breakLine: true } }, { text: "indices 0 and 3\nSolution Found", options: { color: C.text2, fontSize: 14 } }],
    { x: 0.85, y: 3.9, w: 2.7, h: 2.0, objectName: "bf-result-text" });
  card(s, 3.9, 3.7, 3.1, 2.4, "hm-result-card");
  text(s, [{ text: "Hash Map", options: { bold: true, color: C.accent1, fontSize: 18, breakLine: true } }, { text: "3 + 12 = 15", options: { fontFace: "Consolas", fontSize: 22, breakLine: true } }, { text: "indices 1 and 2\nSolution Found", options: { color: C.text2, fontSize: 14 } }],
    { x: 4.15, y: 3.9, w: 2.7, h: 2.0, objectName: "hm-result-text" });
  s.addImage({ path: A("gui_solver.png"), x: 7.3, y: 1.45, w: 5.5, h: 5.5 * 880 / 1124, objectName: "solver-screenshot", altText: "Screenshot of the Two Sum Solver page showing both algorithms on the example" });
  text(s, "Screenshot of the application (Solver page). Both pairs are valid; the selection rules differ. With no pair the result is \u201CNo Solution Found\u201D.", { x: 7.3, y: 5.9, w: 5.5, h: 0.9, fontSize: 12, color: C.text2, objectName: "solver-caption" });
}

// =========================================================================================
pres.addSection({ title: "Algorithms" });

function algoSlide(title, color, notes, bulletsArr, img, aspect) {
  const s = content(title, "Algorithms", notes);
  bullets(s, bulletsArr, { x: 0.6, y: 1.5, w: 6.3, h: 4.9, fontSize: 19, objectName: "algo-bullets" });
  const h = 5.35, w = h * aspect;
  card(s, 7.35, 1.4, 5.4, 5.5, "flow-card");
  s.addImage({ path: A(img), x: 7.35 + (5.4 - Math.min(w, 5.2)) / 2, y: 1.5, w: Math.min(w, 5.2), h: Math.min(w, 5.2) / aspect, objectName: "flowchart-image", altText: "Flowchart of the " + title });
  return s;
}
algoSlide("Brute Force: try every pair", C.accent2,
  "Two nested loops. The outer loop fixes the first element, the inner loop tries every later element. j starts at i plus one, so an element is never combined with itself. Worst case n times n minus one over two additions.",
  [
    "Examine every pair (i, j) with i < j.",
    "Add the two values in 64 bits and compare with the target.",
    "Return the first match: smallest i, then smallest j.",
    "Needs no extra memory: O(1).",
    "Worst case (solution at the end): n(n-1)/2 checks, O(n\u00B2).",
    "Great when n is tiny; impractical when n is large.",
  ], "flowchart_brute_force.png", 1100 / 1026);
algoSlide("Hash Map: one pass with lookup", C.accent1,
  "One pass. For each element compute the complement, look it up among earlier elements, and only then store the current element. Looking up before inserting guarantees no element matches itself.",
  [
    "Scan left to right once.",
    "need = target \u2212 nums[i]; look it up in a hash map (value \u2192 index).",
    "Lookup happens before insertion: no element matches itself.",
    "Only the earliest index of a value is stored (duplicates are safe).",
    "Average time O(n), memory O(n).",
    "Complement outside the 32-bit range is skipped: it cannot exist.",
  ], "flowchart_hash_map.png", 1100 / 1141);

// 7. Pseudocode
{
  const s = content("Pseudocode", "Algorithms",
    "Side by side: nested loops on the left, one loop with a dictionary lookup on the right. Note the 64-bit arithmetic in both.");
  const bf = "function BRUTE_FORCE(nums, target):\n    n <- length(nums)\n    for i from 0 to n - 2:\n        for j from i + 1 to n - 1:\n            if nums[i] + nums[j] = target:\n                return (i, j)\n    return NO SOLUTION";
  const hm = "function HASH_MAP(nums, target):\n    seen <- empty hash map  (value -> index)\n    for i from 0 to n - 1:\n        need <- target - nums[i]\n        if need is in seen:\n            return (seen[need], i)\n        if nums[i] is not in seen:\n            seen[nums[i]] <- i\n    return NO SOLUTION";
  card(s, 0.6, 1.5, 6.0, 4.6, "bf-code-card");
  text(s, "Brute Force", { x: 0.9, y: 1.7, w: 5.4, h: 0.4, fontSize: 18, bold: true, color: C.accent2, objectName: "bf-code-title" });
  text(s, bf, { x: 0.9, y: 2.25, w: 5.5, h: 3.6, fontSize: 15, fontFace: "Consolas", objectName: "bf-code" });
  card(s, 6.85, 1.5, 5.9, 4.6, "hm-code-card");
  text(s, "Hash Map", { x: 7.15, y: 1.7, w: 5.3, h: 0.4, fontSize: 18, bold: true, color: C.accent1, objectName: "hm-code-title" });
  text(s, hm, { x: 7.15, y: 2.25, w: 5.4, h: 3.6, fontSize: 14, fontFace: "Consolas", objectName: "hm-code" });
  text(s, "Both run on 32-bit values with 64-bit sums, targets and complements, so no addition can overflow.", { x: 0.6, y: 6.3, w: 12, h: 0.4, fontSize: 14, color: C.text2, objectName: "code-note" });
}

// 8. Complexity comparison
{
  const s = content("Complexity comparison", "Algorithms",
    "Brute Force is quadratic in time and constant in space. The hash map is linear on average and needs linear memory. The worst case of the hash map is quadratic only with pathological collisions.");
  const hdr = (t) => ({ text: t, options: { bold: true, color: HEX.muted, fill: { color: HEX.panel }, fontSize: 14 } });
  const cell = (t, color) => ({ text: t, options: { color: color || HEX.text, fill: { color: HEX.card }, fontSize: 14 } });
  s.addTable([
    [hdr(""), hdr("Brute Force"), hdr("Hash Map")],
    [cell("Time, best"), cell("O(1)"), cell("O(1)")],
    [cell("Time, average"), cell("O(n\u00B2)", HEX.amber), cell("O(n)", HEX.teal)],
    [cell("Time, worst"), cell("O(n\u00B2)", HEX.amber), cell("O(n) typical, O(n\u00B2) with collisions")],
    [cell("Extra space"), cell("O(1)", HEX.amber), cell("O(n)", HEX.teal)],
    [cell("Data structure"), cell("none"), cell("std::unordered_map")],
    [cell("Pair returned"), cell("smallest first index"), cell("smallest second index")],
  ], { x: 0.6, y: 1.5, w: 7.6, colW: [2.2, 2.4, 3.0], rowH: 0.55, border: { type: "solid", color: HEX.panel, pt: 1 }, fontFace: "Segoe UI", objectName: "complexity-table" });
  card(s, 8.6, 1.5, 4.15, 4.4, "growth-card");
  text(s, [
    { text: "If the input grows 10\u00D7", options: { bold: true, fontSize: 18, breakLine: true, paraSpaceAfter: 12 } },
    { text: "Brute Force: about 100\u00D7 longer", options: { color: C.accent2, fontSize: 17, breakLine: true, paraSpaceAfter: 8 } },
    { text: "Hash Map: about 10\u00D7 longer", options: { color: C.accent1, fontSize: 17, breakLine: true, paraSpaceAfter: 14 } },
    { text: "Big-O predicts how time grows, not how long a run takes on a given machine. The benchmark checks the prediction.", options: { color: C.text2, fontSize: 14 } },
  ], { x: 8.9, y: 1.8, w: 3.6, h: 3.9, objectName: "growth-text" });
}

// =========================================================================================
pres.addSection({ title: "Application" });

// 9. Architecture
{
  const s = content("Implementation architecture", "Application",
    "Clean layers. The core library has no Qt dependency and contains the algorithms, dataset generator, parser, benchmark engine, test suite and CSV writer. The GUI sits on top; the benchmark runs on a worker thread and talks to the GUI only through signals.");
  const layers = [
    ["GUI (Qt 6 Widgets + Charts)", "7 pages, charts, flowcharts, settings, report generator", C.accent1],
    ["Benchmark engine", "steady_clock timing, trials, statistics, cancel flag, progress callbacks", C.accent2],
    ["Testing", "28 edge cases + seeded random cases + independent oracle", C.accent2],
    ["Algorithms and data", "TwoSum (both solutions), dataset generator, input parser, CSV exporter", C.accent2],
  ];
  layers.forEach((l, i) => {
    const y = 1.5 + i * 1.12;
    card(s, 0.6, y, 7.6, 0.95, "layer-card-" + i);
    s.addShape(pres.ShapeType.roundRect, { x: 0.6, y, w: 0.14, h: 0.95, rectRadius: 0.05, fill: { color: l[2] }, line: { color: l[2], width: 0 }, objectName: "layer-mark-" + i });
    text(s, l[0], { x: 0.95, y: y + 0.1, w: 7.0, h: 0.35, fontSize: 17, bold: true, objectName: "layer-title-" + i });
    text(s, l[1], { x: 0.95, y: y + 0.5, w: 7.0, h: 0.35, fontSize: 12.5, color: C.text2, objectName: "layer-desc-" + i });
  });
  text(s, "Layers below the GUI have no Qt dependency (amber).", { x: 0.6, y: 6.1, w: 7.6, h: 0.35, fontSize: 12, color: C.text2, objectName: "layer-note" });
  card(s, 8.6, 1.5, 4.15, 4.9, "thread-card");
  text(s, [
    { text: "Responsive benchmarking", options: { bold: true, fontSize: 18, breakLine: true, paraSpaceAfter: 10 } },
    { text: "Worker runs on its own QThread", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Never touches widgets: progress and results travel by queued signals", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Cancel = shared atomic flag, checked between trials", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Thread is stopped and joined before results are published", options: { bullet: { indent: 16 } } },
  ], { x: 8.9, y: 1.8, w: 3.6, h: 4.4, fontSize: 14.5, objectName: "thread-text" });
}

// 10. GUI screenshots
{
  const s = content("The desktop application", "Application",
    "These are real screenshots of the running application, rendered with Qt's offscreen platform. Seven pages: Overview, Solver, Comparison, Benchmark Lab, Test Cases, Reports, Settings. Brute Force is always amber and Hash Map always teal.");
  const shots = [["gui_overview.png", "Overview: algorithm cards, latest results, test summary, chart"], ["gui_benchmark.png", "Benchmark Lab: trials, table and live chart"]];
  shots.forEach((sh, i) => {
    const x = 0.6 + i * 6.2, w = 5.95, h = 3.75;
    card(s, x, 1.45, w, h + 0.1, "shot-card-" + i);
    s.addImage({ path: A(sh[0]), x: x + 0.05, y: 1.5, w: w - 0.1, h: h, sizing: { type: "cover", w: w - 0.1, h: h }, objectName: "shot-" + i, altText: "Screenshot: " + sh[1] });
    text(s, sh[1], { x, y: 1.45 + h + 0.2, w, h: 0.35, fontSize: 14, bold: true, align: "center", objectName: "shot-caption-" + i });
  });
  bullets(s, [
    "Seven pages: Overview, Solver, Comparison, Benchmark Lab, Test Cases, Reports, Settings; dark theme plus an optional light theme.",
    "Input validation with clear messages, highlighted result cells, step-by-step traces; the Benchmark Lab stays responsive and can be cancelled.",
  ], { x: 0.6, y: 5.8, w: 12.1, h: 1.0, fontSize: 14, objectName: "gui-bullets" });
}

// =========================================================================================
pres.addSection({ title: "Evaluation" });

// 11. Testing
{
  const s = content("Testing results", "Evaluation",
    "Every test runs both algorithms and checks existence, valid and different indices, values from those indices, the sum, and agreement. Beyond the in-app suite, the unit tests include a differential test of twenty thousand random cases, and two deliberately injected bugs were both caught.");
  stat(s, 0.6, 1.5, 2.8, String(tests.total), "tests executed", C.text1, "t-total");
  stat(s, 3.6, 1.5, 2.8, String(tests.passed), "passed", C.accent4, "t-pass");
  stat(s, 6.6, 1.5, 2.8, String(tests.failed), "failed", tests.failed ? C.accent5 : C.accent4, "t-fail");
  stat(s, 9.6, 1.5, 3.15, tests.status, tests.passPercent.toFixed(1) + " % pass rate", tests.failed ? C.accent5 : C.accent4, "t-status");
  card(s, 0.6, 3.1, 6.0, 3.6, "cover-card");
  text(s, "What is covered", { x: 0.9, y: 3.25, w: 5.4, h: 0.4, fontSize: 18, bold: true, objectName: "cover-title" });
  bullets(s, [
    "Empty, single and two-element arrays",
    "Duplicates, negatives, zero, negative target",
    "Several valid pairs; no solution",
    "INT_MIN / INT_MAX boundaries and overflow traps",
    "500 seeded random cases vs an independent oracle",
  ], { x: 0.9, y: 3.75, w: 5.4, h: 2.9, fontSize: 14.5, objectName: "cover-bullets" });
  card(s, 6.85, 3.1, 5.9, 3.6, "qa-card");
  text(s, "Quality assurance beyond the app", { x: 7.15, y: 3.25, w: 5.3, h: 0.4, fontSize: 18, bold: true, objectName: "qa-title" });
  bullets(s, [
    "184 unit checks, incl. 20,000-case differential test",
    "Injected overflow bug and element-reuse bug were caught",
    "15 GUI scenario tests (clicks, typing, benchmark, cancel, CSV, report)",
    "AddressSanitizer + UBSan run clean on the core",
  ], { x: 7.15, y: 3.75, w: 5.3, h: 2.9, fontSize: 14.5, objectName: "qa-bullets" });
}

// 12. Methodology
{
  const s = content("Benchmark methodology", "Evaluation",
    "For each dataset size the same array and target go to both algorithms, five trials each. Only the algorithm call is inside the timed region. Dataset generation, verification, logging and drawing are outside. The seed is fixed so results are reproducible.");
  const steps = [
    ["1", "Generate", "random 32-bit array, unique planted pair at the end (worst case)"],
    ["2", "Same input", "identical array and target for both algorithms"],
    ["3", "Time", "steady_clock around the call only; " + bench.repetitions + " trials each"],
    ["4", "Consume", "result checked after the clock stops; optimisation barrier"],
    ["5", "Aggregate", "average, median, min, max, std dev, speedup"],
  ];
  steps.forEach((st, i) => {
    const x = 0.6 + i * 2.5;
    card(s, x, 1.6, 2.3, 2.6, "step-card-" + i);
    s.addShape(pres.ShapeType.ellipse, { x: x + 0.2, y: 1.8, w: 0.55, h: 0.55, fill: { color: C.accent1 }, line: { color: C.accent1, width: 0 }, objectName: "step-badge-" + i });
    text(s, st[0], { x: x + 0.2, y: 1.8, w: 0.55, h: 0.55, align: "center", valign: "middle", fontSize: 16, bold: true, color: C.background1, objectName: "step-num-" + i });
    text(s, st[1], { x: x + 0.2, y: 2.5, w: 1.9, h: 0.35, fontSize: 16, bold: true, objectName: "step-title-" + i });
    text(s, st[2], { x: x + 0.2, y: 2.9, w: 1.95, h: 1.2, fontSize: 12, color: C.text2, objectName: "step-desc-" + i });
  });
  card(s, 0.6, 4.55, 12.15, 2.1, "limits-card");
  text(s, "Limits stated honestly", { x: 0.9, y: 4.7, w: 5, h: 0.35, fontSize: 16, bold: true, objectName: "limits-title" });
  bullets(s, [
    "One machine, a general-purpose OS: background activity and CPU frequency affect every trial (all trials are shown).",
    "Timer resolution here is about " + Math.round(bench.timerResolutionNs) + " ns; very short runs are less precise. The first Hash Map trial can include cold-start cost.",
    "Warm-up is off by default so that exactly " + bench.repetitions + " executions are recorded; it can be enabled in Settings.",
  ], { x: 0.9, y: 5.1, w: 11.6, h: 1.5, fontSize: 13.5, objectName: "limits-bullets" });
}

// 13. Actual results (native table)
{
  const s = content("Actual benchmark results", "Evaluation",
    "These numbers come straight from the application run on this machine, " + bench.repetitions + " trials per algorithm and size. At the smallest size the hash map is not faster: its fixed costs matter. From a few thousand elements on, the quadratic cost of Brute Force dominates.");
  const hdr = (t) => ({ text: t, options: { bold: true, color: HEX.muted, fill: { color: HEX.panel }, fontSize: 14, align: "right" } });
  const c = (t, color, bold) => ({ text: t, options: { color: color || HEX.text, fill: { color: HEX.card }, fontSize: 14, align: "right", bold: !!bold } });
  const rows = [[{ text: "Dataset size", options: { bold: true, color: HEX.muted, fill: { color: HEX.panel }, fontSize: 14 } }, hdr("Brute Force avg"), hdr("Brute Force median"), hdr("Hash Map avg"), hdr("Hash Map median"), hdr("Speedup")]];
  sizes.forEach((r) => {
    rows.push([
      { text: num(r.size), options: { color: HEX.text, fill: { color: HEX.card }, fontSize: 14 } },
      c(fmt(r.bruteForce.averageNs), HEX.amber, true), c(fmt(r.bruteForce.medianNs)),
      c(fmt(r.hashMap.averageNs), HEX.teal, true), c(fmt(r.hashMap.medianNs)),
      c(sx(r.speedup), r.speedup >= 1 ? HEX.green : HEX.red, true),
    ]);
  });
  s.addTable(rows, { x: 0.6, y: 1.5, w: 12.15, colW: [2.0, 2.2, 2.2, 2.0, 2.0, 1.75], rowH: 0.52, border: { type: "solid", color: HEX.panel, pt: 1 }, fontFace: "Segoe UI", objectName: "results-table" });
  text(s, "Speedup = Brute Force average / Hash Map average. Run: " + bench.timestamp + ", " + bench.buildType + ", " + bench.compiler + ", " + bench.repetitions + " trials, seed " + bench.seed + ", solution at the end of the array.",
    { x: 0.6, y: 1.5 + 0.52 * (sizes.length + 1) + 0.3, w: 12.1, h: 0.7, fontSize: 12.5, color: C.text2, objectName: "results-note" });
  const growth = [];
  for (let i = 1; i < sizes.length; i++) {
    const a = sizes[i - 1], b = sizes[i], k = b.size / a.size;
    if (k >= 5) growth.push({ k, bf: b.bruteForce.averageNs / a.bruteForce.averageNs, hm: b.hashMap.averageNs / a.hashMap.averageNs, from: a.size, to: b.size });
  }
  if (growth.length) {
    const g = growth[growth.length - 1];
    const y0 = 1.5 + 0.52 * (sizes.length + 1) + 1.15;
    card(s, 0.6, y0, 12.15, 1.15, "growth-callout-card");
    text(s, [
      { text: "Growth from n = " + num(g.from) + " to " + num(g.to) + " (\u00D7" + g.k.toFixed(0) + "):  ", options: { bold: true } },
      { text: "Brute Force \u00D7" + g.bf.toFixed(1) + " (O(n\u00B2) predicts \u00D7" + (g.k * g.k).toFixed(0) + ")", options: { color: C.accent2, bold: true } },
      { text: "   |   ", options: { color: C.text2 } },
      { text: "Hash Map \u00D7" + g.hm.toFixed(1) + " (O(n) predicts \u00D7" + g.k.toFixed(0) + ")", options: { color: C.accent1, bold: true } },
    ], { x: 0.9, y: y0 + 0.3, w: 11.6, h: 0.6, fontSize: 16, valign: "middle", objectName: "growth-callout-text" });
  }
}

// 14. Native charts from the real data
{
  const s = content("Charts: measured time and speedup", "Evaluation",
    "Both charts are drawn from the measured values. The time axis is logarithmic, so a straight line means a power law: the steeper line is Brute Force. The speedup grows with n.");
  const labels = sizes.map((r) => num(r.size));
  const bfUs = sizes.map((r) => +(r.bruteForce.averageNs / 1000).toFixed(3));
  const hmUs = sizes.map((r) => +(r.hashMap.averageNs / 1000).toFixed(3));
  card(s, 0.6, 1.45, 6.6, 5.35, "chart-card-time");
  s.addChart(pres.charts.LINE, [{ name: "Brute Force", labels, values: bfUs }, { name: "Hash Map", labels, values: hmUs }], {
    x: 0.75, y: 1.55, w: 6.3, h: 5.15, chartColors: [HEX.amber, HEX.teal],
    showTitle: true, title: "Average time vs dataset size (\u00B5s, log scale)", titleColor: HEX.text, titleFontSize: 14, titleFontFace: "+mn-lt",
    valAxisLogScaleBase: 10, valAxisMinVal: 1, valAxisLabelColor: HEX.muted, catAxisLabelColor: HEX.muted, valAxisLabelFontFace: "+mn-lt", catAxisLabelFontFace: "+mn-lt",
    valGridLine: { color: HEX.panel, size: 0.75 }, catGridLine: { style: "none" }, lineSize: 3, lineDataSymbolSize: 9,
    showLegend: true, legendPos: "b", legendColor: HEX.text, legendFontFace: "+mn-lt", showCatAxisTitle: true, catAxisTitle: "Dataset size n", catAxisTitleColor: HEX.muted,
    objectName: "chart-time",
  });
  card(s, 7.4, 1.45, 5.35, 5.35, "chart-card-speedup");
  s.addChart(pres.charts.BAR, [{ name: "Speedup", labels, values: sizes.map((r) => +r.speedup.toFixed(2)) }], {
    x: 7.55, y: 1.55, w: 5.05, h: 5.15, barDir: "col", chartColors: [HEX.teal],
    showTitle: true, title: "Speedup, Brute Force avg / Hash Map avg (linear scale)", titleColor: HEX.text, titleFontSize: 14, titleFontFace: "+mn-lt",
    showValue: true, dataLabelPosition: "outEnd", dataLabelColor: HEX.text, dataLabelFormatCode: "0.00\"\u00D7\"", dataLabelFontFace: "+mn-lt",
    valAxisLabelColor: HEX.muted, catAxisLabelColor: HEX.muted, valAxisLabelFontFace: "+mn-lt", catAxisLabelFontFace: "+mn-lt",
    valGridLine: { color: HEX.panel, size: 0.75 }, catGridLine: { style: "none" }, showLegend: false,
    showCatAxisTitle: true, catAxisTitle: "Dataset size n", catAxisTitleColor: HEX.muted, objectName: "chart-speedup",
  });
}

// 15. Charts exported by the application
{
  const s = content("Charts exported by the application", "Evaluation",
    "These four PNG files are exported by the application itself and are the same images used in the technical report. Chart one shows every individual trial of the largest dataset size, so the variation is visible.");
  const imgs = [["chart1_trial_times.png", "Every trial, largest size"], ["chart2_time_vs_size.png", "Time vs size (log-log)"], ["chart3_average_comparison.png", "Average time per size"], ["chart4_speedup.png", "Speedup"]];
  imgs.forEach((im, i) => {
    const col = i % 2, row = Math.floor(i / 2);
    const w = 4.5, h = w * 620 / 1100, x = 1.2 + col * 5.9, y = 1.35 + row * 2.7;
    s.addImage({ path: A(im[0]), x, y, w, h, objectName: "export-chart-" + i, altText: "Exported chart: " + im[1] });
    text(s, im[1], { x, y: y + h + 0.05, w, h: 0.3, fontSize: 12, color: C.text2, align: "center", objectName: "export-caption-" + i });
  });
}

// =========================================================================================
pres.addSection({ title: "Wrap-up" });

// 16. Discussion
{
  const s = content("Discussion", "Wrap-up",
    "Three observations. First, at n equals one hundred the hash map is not faster: allocation and hashing cost more than a few comparisons. Second, the growth factors follow the theory closely. Third, the price of speed is memory.");
  const small = first, big = last;
  const cards = [
    ["Small inputs", C.accent2, "At n = " + num(small.size) + " the speedup is " + sx(small.speedup) + (small.speedup < 1 ? ": Hash Map is slower. Allocation and hashing outweigh a few comparisons." : ".") + " Big-O hides constant factors."],
    ["Large inputs", C.accent1, "At n = " + num(big.size) + " Brute Force needs " + fmt(big.bruteForce.averageNs) + " versus " + fmt(big.hashMap.averageNs) + ": a speedup of " + sx(big.speedup) + "."],
    ["Theory vs measurement", C.accent4, "Measured growth between sizes tracks k\u00B2 for Brute Force and about k for Hash Map; deviations come from caches, allocation and timer noise."],
    ["Trade-off", C.accent5, "Hash Map buys speed with O(n) memory. Brute Force wins on simplicity and memory for tiny arrays."],
  ];
  cards.forEach((c, i) => {
    const col = i % 2, row = Math.floor(i / 2);
    const x = 0.6 + col * 6.15, y = 1.5 + row * 2.65;
    card(s, x, y, 6.0, 2.45, "disc-card-" + i);
    s.addShape(pres.ShapeType.ellipse, { x: x + 0.25, y: y + 0.28, w: 0.28, h: 0.28, fill: { color: c[1] }, line: { color: c[1], width: 0 }, objectName: "disc-dot-" + i });
    text(s, c[0], { x: x + 0.7, y: y + 0.22, w: 5.0, h: 0.4, fontSize: 18, bold: true, objectName: "disc-title-" + i });
    text(s, c[2], { x: x + 0.3, y: y + 0.8, w: 5.4, h: 1.5, fontSize: 16, color: C.text2, objectName: "disc-text-" + i });
  });
}

// 17. Conclusion
{
  const s = content("Conclusion", "Wrap-up",
    "Summarise: two algorithms, verified, measured. The experiment confirms the theory: quadratic versus linear growth. The deliverables are the application, the report, this presentation and the CSV of real measurements.");
  bullets(s, [
    "Both algorithms implemented from scratch in C++17 and verified: " + tests.passed + " of " + tests.total + " tests passed.",
    "Measured: Hash Map was " + sx(last.speedup) + " faster than Brute Force at n = " + num(last.size) + (first.speedup < 1 ? ", but slower at n = " + num(first.size) + "." : "."),
    "Growth between dataset sizes follows O(n\u00B2) versus O(n) closely; constant factors decide small inputs.",
    "Deliverables: desktop app, technical report (Markdown + PDF), CSV of measured trials, this deck, demo guide.",
  ], { x: 0.6, y: 1.5, w: 7.4, h: 4.6, fontSize: 18, objectName: "conclusion-bullets" });
  card(s, 8.4, 1.5, 4.35, 4.6, "next-card");
  text(s, [
    { text: "Live demo", options: { bold: true, fontSize: 20, color: C.accent1, breakLine: true, paraSpaceAfter: 10 } },
    { text: "Normal, duplicate, negative and no-solution examples", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Run both algorithms", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Run the automated tests", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Run the 5-trial benchmark, compare charts", options: { bullet: { indent: 16 }, breakLine: true, paraSpaceAfter: 6 } },
    { text: "Export CSV", options: { bullet: { indent: 16 } } },
  ], { x: 8.7, y: 1.8, w: 3.8, h: 4.0, fontSize: 15, objectName: "demo-text" });
  text(s, "Thank you. Questions?", { x: 0.6, y: 6.3, w: 8, h: 0.5, fontSize: 20, bold: true, color: C.accent1, objectName: "closing" });
}

(async () => {
  const out = path.join(ROOT, "presentation", "TwoSum_Presentation.pptx");
  await pres.writeFile({ fileName: out });
  try {
    const { applyTheme } = require("/mnt/skills/public/pptx/scripts/apply_theme.js");
    await applyTheme(out, THEME);
    console.log("theme applied");
  } catch (e) {
    console.log("applyTheme not available (" + e.message + "); scheme colours fall back to Office defaults");
  }
  console.log("written", out);
})();
