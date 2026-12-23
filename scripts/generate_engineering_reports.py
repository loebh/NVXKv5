from datetime import date
from pathlib import Path

from docx import Document
from docx.enum.section import WD_SECTION
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt, RGBColor


ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
OUT = ROOT


def add_page_number(paragraph):
    paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = paragraph.add_run()
    fld_begin = OxmlElement("w:fldChar")
    fld_begin.set(qn("w:fldCharType"), "begin")
    instr_text = OxmlElement("w:instrText")
    instr_text.set(qn("xml:space"), "preserve")
    instr_text.text = "PAGE"
    fld_end = OxmlElement("w:fldChar")
    fld_end.set(qn("w:fldCharType"), "end")
    run._r.append(fld_begin)
    run._r.append(instr_text)
    run._r.append(fld_end)


def setup_document(title, subtitle):
    doc = Document()
    section = doc.sections[0]
    section.top_margin = Inches(0.7)
    section.bottom_margin = Inches(0.7)
    section.left_margin = Inches(0.75)
    section.right_margin = Inches(0.75)

    styles = doc.styles
    styles["Normal"].font.name = "Aptos"
    styles["Normal"].font.size = Pt(10)
    styles["Title"].font.name = "Aptos Display"
    styles["Title"].font.color.rgb = RGBColor(20, 86, 112)
    for level in (1, 2, 3):
        style = styles[f"Heading {level}"]
        style.font.name = "Aptos Display"
        style.font.color.rgb = RGBColor(20, 86, 112)

    heading = doc.add_heading(title, 0)
    heading.alignment = WD_ALIGN_PARAGRAPH.CENTER
    sub = doc.add_paragraph(subtitle)
    sub.alignment = WD_ALIGN_PARAGRAPH.CENTER
    sub.runs[0].italic = True
    sub.runs[0].font.color.rgb = RGBColor(90, 90, 90)
    doc.add_paragraph(f"Report date: {date(2026, 12, 14).isoformat()}")
    doc.add_heading("Document Scope", level=1)
    doc.add_paragraph(
        "This report records implementation and measured state on the audited NVXK repository. "
        "It does not claim unperformed hardware-counter or cross-library comparison results."
    )
    add_page_number(section.footer.paragraphs[0])
    return doc


def add_table(doc, headers, rows, widths=None):
    table = doc.add_table(rows=1, cols=len(headers))
    table.style = "Table Grid"
    for i, header in enumerate(headers):
        cell = table.rows[0].cells[i]
        cell.text = header
        for run in cell.paragraphs[0].runs:
            run.bold = True
            run.font.color.rgb = RGBColor(255, 255, 255)
        tc_pr = cell._tc.get_or_add_tcPr()
        shd = tc_pr.find(qn("w:shd"))
        if shd is None:
            shd = OxmlElement("w:shd")
            tc_pr.append(shd)
        shd.set(qn("w:fill"), "145670")
    for row in rows:
        cells = table.add_row().cells
        for i, value in enumerate(row):
            cells[i].text = str(value)
    doc.add_paragraph()


def save(doc, name):
    path = OUT / name
    doc.save(path)
    print(path)


technical = setup_document(
    "NVXK V5.0.0 Technical Report",
    "Architecture, kernel design, SIMD implementation, memory hierarchy, and reliability",
)

technical.add_heading("1. Project Architecture", level=1)
technical.add_paragraph(
    "NVXK v5 is a C++17 CPU numerical library with C and C++ public interfaces. "
    "The core is independent of the web workbench and provides GEMM, adaptive planning, "
    "64-byte aligned workspace management, hardware detection, scalar kernels, AVX2+FMA kernels, "
    "and runtime dispatch."
)

technical.add_heading("2. Kernel and Backend Design", level=1)
add_table(
    technical,
    ["Area", "Implemented behavior"],
    [
        ["FP32 GEMM", "Packed BLIS-style 6×16 microkernel, intrinsics path, guarded inline-assembly path."],
        ["FP64 GEMM", "Packed AVX2 6×8 microkernel path."],
        ["Thin shapes", "Streaming thin-M/thin-N kernels avoid packing where M or N is 1–4."],
        ["Scalar fallback", "Portable IKJ and generalized BLAS-style row implementation."],
        ["Vector backend", "Vendored Google Highway runtime-dispatched vector/AI operations."],
        ["Optional backends", "BLIS and hwloc integrations remain optional and do not leak through public core headers."],
    ],
)

technical.add_heading("3. Memory Hierarchy and Workspace", level=1)
technical.add_paragraph(
    "The planner derives KC, MC, and NC with detected L1d/L2/L3 sizes and applies a memory budget. "
    "The workspace stores a shared packed B panel and cache-line-padded thread-local A slots. "
    "All scratch allocations are 64-byte aligned and reusable."
)

technical.add_heading("4. Planner and Threading", level=1)
technical.add_paragraph(
    "The adaptive planner predicts compute/memory time and OpenMP overhead, chooses M/N parallel axes, "
    "and can select a single-thread plan when synchronization or SMT penalties dominate. "
    "Workspace budget clamp logic degrades to scalar work if the smallest BLIS tile cannot fit. "
    "Measured i7-7700 experiments retain the 6×16 ASM microkernel for 1-thread FP32 plans and switch "
    "threaded FP32 plans to intrinsics when 4-thread ASM was neutral/slightly slower."
)

technical.add_heading("5. Numerical Reliability", level=1)
technical.add_paragraph(
    "Automated tests cover odd dimensions, small shapes, large-K GEMM, FP32/FP64, transposed/strided BLAS cases, "
    "vector operations, workspace behavior, threading, and workbench integration. "
    "The measured baseline suite passed 3/3 CTest targets."
)

technical.add_heading("5.1 Elementwise Vector Routing", level=1)
technical.add_paragraph(
    "For Auto vector dispatch, large FP32/FP64 vec_add, vec_sub, and vec_mul calls now use native AVX2 loops instead of Highway "
    "when the i7-7700 style AVX2 target is available. Explicit Scalar and explicit Highway requests remain "
    "unchanged. Complex and reduction-oriented vector operations continue to use Highway when it measured faster."
)

technical.add_heading("6. Known Limitations", level=1)
technical.add_paragraph(
    "BLIS and OpenBLAS reference comparisons were not available as a verified local library pair. "
    "Hardware performance counters were not used in this run. "
    "No claim of portability to hardware outside the measured i7-7700 environment is made."
)
save(technical, "NVXK_Technical_Report.docx")


performance = setup_document(
    "NVXK V5.0.0 Performance Report",
    "Measured benchmark environment, methodology, raw thread-sweep results, and analysis",
)

performance.add_heading("1. Benchmark Environment", level=1)
add_table(
    performance,
    ["Property", "Measured value"],
    [
        ["CPU", "Intel(R) Core(TM) i7-7700 CPU @ 3.60 GHz"],
        ["Cores / threads", "4 physical / 8 logical"],
        ["Caches", "L1d 32 KiB, L2 256 KiB, L3 8192 KiB"],
        ["Compiler", "MSYS2 UCRT64 MinGW-W64 GCC"],
        ["Build", "CMake Release with C++17 and OpenMP"],
        ["Cache policy", "Warm-cache for post-change sweep"],
        ["Timed samples", "5 runs per thread count"],
        ["Precision", "FP32"],
    ],
)

performance.add_heading("2. Methodology", level=1)
performance.add_paragraph(
    "Warm-up is run before measurement. The benchmark performs timed samples and reports median latency, "
    "minimum, mean, standard deviation, P95/P99, GFLOPS, workspace bytes, and max relative error. "
    "GFLOPS is 2×M×K×N divided by execution seconds."
)

performance.add_heading("3. Post-Change 512×512×512 Results", level=1)
add_table(
    performance,
    ["Threads", "Median seconds", "GFLOPS", "Workspace KiB", "Max relative error"],
    [
        ["1", "0.0051165125", "52.4645", "650", "1.3587e-05"],
        ["2", "0.0038032250", "70.5810", "790", "1.3587e-05"],
        ["4", "0.00336876875", "79.6836", "1064", "1.3587e-05"],
    ],
)
performance.add_paragraph(
    "Raw CSV: results/archive/i7-7700-v5/postchange_512_thread_sweep.csv"
)

performance.add_heading("4. Baseline Observations", level=1)
add_table(
    performance,
    ["Observation", "Measured value", "Policy"],
    [
        ["128³ AVX2", "51.42 GFLOPS, 0.000082 s median", "Warm-cache, 1 thread"],
        ["512³ adaptive", "115.28 GFLOPS, 0.0023286 s median", "Cold-cache, planner selected 8 threads"],
    ],
)
performance.add_paragraph(
    "The cold baseline and warm thread-sweep are preserved but are not presented as a direct before/after "
    "performance comparison because cache mode differs. "
)

performance.add_heading("5. Thread Sweep Analysis", level=1)
performance.add_paragraph(
    "On the measured i7-7700, increasing from 1 to 2 threads improved median throughput from 52.46 to "
    "70.58 GFLOPS (34.5%) and 4 threads reached 79.68 GFLOPS (51.9% above 1 thread). "
    "These values demonstrate the benchmark now records the requested thread count independently; "
    "A later controlled 512³ sweep measured 74.00, 117.78, 163.05, and 198.09 GFLOPS at 1T/2T/4T/8T."
)

performance.add_heading("6. Core Microkernel Experiments", level=1)
add_table(
    performance,
    ["Experiment", "Baseline", "Result", "Decision"],
    [
        ["512³ 1T intrinsics vs ASM", "Intrinsics 90.44 GFLOPS", "ASM 93.67 GFLOPS (+3.57%)", "Retain ASM for 1T"],
        ["512³ 4T intrinsics vs ASM", "Intrinsics 177.782 GFLOPS", "ASM 176.900 GFLOPS (-0.50%)", "Use intrinsics for threaded plan"],
        ["512³ 4T M-axis vs N-axis", "M-axis 159.885 GFLOPS", "N-axis 174.545 GFLOPS (+9.17%)", "Use N-axis for 384–512 FP32 squares"],
        ["512³ 4T MC/KC/NC grid", "Default 180.84 GFLOPS", "Best tested override 181.118 GFLOPS", "Neutral; no default tile change"],
        ["Remove ASM prefetch instructions", "67.21 GFLOPS", "62.72 GFLOPS (-6.69%)", "Reverted"],
    ],
)

performance.add_heading("7. Final Physical-Core and SMT Sweep", level=1)
add_table(
    performance,
    ["Threads", "Median seconds", "GFLOPS", "Speedup vs 1T"],
    [
        ["1", "0.003628", "74.00", "1.00×"],
        ["2", "0.002279", "117.78", "1.59×"],
        ["4", "0.001646", "163.05", "2.20×"],
        ["8", "0.001355", "198.09", "2.68×"],
    ],
)
performance.add_paragraph(
    "The 4T result represents the four physical cores. The 8T result represents SMT on the same physical cores "
    "and provided only 21.50% additional throughput over 4T in this run."
)

performance.add_heading("8. Vector Add Result", level=1)
add_table(
    performance,
    ["Backend / operation", "Measured result"],
    [
        ["Scalar/Hwy suite vec_add", "Scalar 18.733 GB/s; Highway 15.023 GB/s"],
        ["Direct native AVX2 comparator", "15.737 GB/s"],
        ["Native add/sub/mul exact test", "4096-element FP32 outputs exactly matched Scalar for all three operations"],
        ["Other 1M-element Highway operations", "dot 16.654 GB/s and layernorm 11.899 GB/s in one Highway suite run"],
    ],
)

performance.add_heading("9. Regressions and Unverified Results", level=1)
performance.add_paragraph(
    "The speculative ASM prefetch removal was reverted after a measured 6.69% 1T regression. "
    "Tile overrides did not produce a stable gain large enough to justify changing the planner defaults. "
    "OpenBLAS/BLIS comparison, cold/warm direct delta, "
    "and hardware-counter analysis remain unverified."
)
save(performance, "NVXK_Performance_Report.docx")


development = setup_document(
    "NVXK V5.0.0 Development Report",
    "Implemented changes, engineering decisions, validation evidence, and remaining work",
)

development.add_heading("1. Engineering Changes", level=1)
add_table(
    development,
    ["Change", "Files", "Validation"],
    [
        ["V5.0.0 release metadata", "CMakeLists.txt, API/config/UI/tests", "CMake and runtime metadata consistently report 5.0.0; workbench smoke passed."],
        ["Core planner dispatch", "src/nvxk_planner.cpp", "Kept 1T ASM; threaded FP32 uses intrinsics. CTest: 3/3 passed."],
        ["Elementwise vector dispatch", "src/backends/highway/nvxk_highway_backend.cpp", "Native AVX2 add/sub/mul for Auto; exact equivalence and Scalar override tests passed."],
        ["Tile experiment controls", "benchmarks/main.cpp", "MC/KC/NC CLI controls; tested 512³ 4T grid without a stable default change."],
        ["Benchmark thread sweep", "benchmarks/main.cpp", "1T/2T/4T post-change rows confirmed; numerical error 1.3587e-05."],
        ["Bilingual Knowledge and status localization", "ui/web/index.html", "Node.js JavaScript syntax check passed; Workbench CTest passed."],
        ["Baseline audit", "docs/NVXK_BASELINE_AUDIT.md", "Dedicated pre-change architecture and measurement record created."],
        ["Engineering changelog", "NVXK_ENGINEERING_CHANGELOG.md", "Meaningful changes recorded with actual baseline/result fields."],
        ["README benchmark data", "README.md", "Warm thread-sweep data and raw CSV link added."],
    ],
)

development.add_heading("2. Engineering Decisions", level=1)
development.add_paragraph(
    "The first implementation pass prioritized measurable infrastructure correctness over speculative microkernel rewrites. "
    "Adaptive algorithms were changed from planner-selected-only benchmark execution to a requested manual thread sweep "
    "so the benchmark suite reports identical shapes under controlled thread counts."
)

development.add_heading("3. Validation", level=1)
add_table(
    development,
    ["Check", "Result"],
    [
        ["CMake Release build", "Passed; nvxk, nvxk_core, workbench, tests, and CLI targets built."],
        ["CTest", "3/3 suites passed."],
        ["Numerical benchmark", "Post-change 512³ validation passed; max relative error 1.3587e-05."],
        ["UI JavaScript", "node --check passed after final syntax correction."],
        ["MinGW runtime issue", "Resolved by adding C:\\msys64\\ucrt64\\bin to PATH for build/test/benchmark processes."],
    ],
)

development.add_heading("4. Remaining Limitations", level=1)
development.add_paragraph(
    "The English Knowledge implementation uses implementation-specific labels and generic English technical explanations. "
    "It should be expanded article-by-article against final source documentation. "
    "OpenBLAS/BLIS, 8T SMT sweeps, cold/warm direct comparisons, and PMU counters remain to be verified in future runs."
)

development.add_heading("5. Next Engineering Priorities", level=1)
development.add_paragraph(
    "1. Add 8-thread and physical-core benchmark sweeps using the corrected thread-count path.\n"
    "2. Run direct cold/warm baseline comparisons for kernel changes.\n"
    "3. Optimize or replace the highest-cost planner/kernel paths only after an instrumented ASM comparison.\n"
    "4. Complete article-specific English Knowledge text rather than generic section explanations.\n"
    "5. Add browser automation for Vietnamese/English persistence and dynamic view coverage."
)
save(development, "NVXK_Development_Report.docx")
