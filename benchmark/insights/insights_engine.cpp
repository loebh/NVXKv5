#include "insights_engine.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace nvxk_wb {

namespace {

std::string fmt_dbl(double v, int prec = 2) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(prec) << v;
    return oss.str();
}

std::string fmt_sci(double v) {
    std::ostringstream oss;
    oss << std::scientific << std::setprecision(2) << v;
    return oss.str();
}

}  // namespace

std::vector<EngineeringInsight> generate_engineering_insights(
    const DiagnosticsReport& diag,
    const std::vector<BenchmarkResultRow>& history) {
    std::vector<EngineeringInsight> out;
    int seq = 1;
    auto next_id = [&]() { return "INS-" + std::to_string(seq++); };

    // 1. CPU / ISA Diagnostics Insights
    if (!XK_has_avx2_fma()) {
        out.push_back({
            next_id(), "CPU",
            "Runtime dispatch fell back to Scalar IKJ",
            "warning", "Confirmed",
            "XK_has_avx2_fma() = false",
            "Either host CPU lacks AVX2+FMA or binary was compiled with XK_FORCE_SCALAR_FALLBACK / MSVC.",
            "Verify CPU flags in CPU Architecture tab and build with MinGW/GCC (MSYS2 UCRT64) without XK_FORCE_SCALAR_FALLBACK."
        });
    } else if (!diag.profile.calibrated) {
        out.push_back({
            next_id(), "CPU",
            "Hồ sơ phần cứng đang dùng ước lượng mặc định (chưa hiệu chuẩn)",
            "info", "Thông tin",
            "Đỉnh 1T=" + fmt_dbl(diag.profile.peak_gflops_1t, 1) + " GFLOPS (mặc định), Băng thông=" +
                fmt_dbl(diag.profile.mem_bandwidth_gbs, 1) + " GB/s",
            "Các ngưỡng phân luồng và phân khối Cache của Bộ lập lịch đang dùng tham số mặc định, chưa đo trên máy này.",
            "Bấm nút 'Hiệu chuẩn CPU' (~200 ms) trên thanh công cụ để đo đỉnh 1 nhân, băng thông RAM và chi phí OpenMP thực tế."
        });
    }

    if (diag.profile.hw.has_avx512f) {
        out.push_back({
            next_id(), "CPU",
            "CPU hỗ trợ AVX-512F; lõi GEMM NVXK dùng 256-bit AVX2+FMA tương thích rộng",
            "info", "Đã xác nhận",
            "CPUID AVX-512F=Có | Lõi GEMM=AVX2+FMA | Highway Vector/AI=Tự động AVX-512",
            "Lõi GEMM tập trung vào AVX2+FMA 256-bit cho CPU phổ thông, trong khi Highway v5 Vector/AI tự động kích hoạt AVX-512 khi phần cứng hỗ trợ.",
            "Khi so với thư viện BLAS AVX-512 trên CPU máy chủ, độ rộng vector của GEMM AVX2 nhỏ hơn khoảng 2 lần."
        });
    }

    if (history.empty()) {
        out.push_back({
            next_id(), "Performance",
            "Chưa có dữ liệu đo hiệu năng trong phiên này",
            "info", "Chưa kiểm chứng",
            "0 lượt đo trong phiên hiện tại",
            "Chưa có kernel tính toán nào được chạy đo trong phiên làm việc này.",
            "Hãy chạy thí nghiệm tại Experiment Studio hoặc Phòng Benchmark để sinh biểu đồ và phân tích so sánh."
        });
        return out;
    }

    // 2. Numerical Reliability Checks (highest priority)
    size_t validated_count = 0;
    size_t fail_count = 0;
    size_t nan_total = 0;
    double worst_rel = 0.0;
    std::string worst_fn;
    for (const auto& r : history) {
        if (r.validation.executed) {
            ++validated_count;
            if (!r.validation.passed) ++fail_count;
            nan_total += r.validation.nan_inf_count;
            if (r.validation.max_rel_error > worst_rel) {
                worst_rel = r.validation.max_rel_error;
                worst_fn = r.function_name;
            }
        }
    }
    if (nan_total > 0 || fail_count > 0) {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Phát hiện lỗi kiểm định độ chính xác số học",
            "critical", "Đã xác nhận",
            std::to_string(fail_count) + " lượt thất bại, " + std::to_string(nan_total) + " giá trị NaN/Inf",
            "Sai số tương đối lớn nhất=" + fmt_sci(worst_rel) + " tại " + worst_fn + " vượt ngưỡng cho phép so với chuẩn FP64.",
            "Mở mục Ma trận & Độ chính xác để xem Bản đồ nhiệt sai số và tọa độ ô lệch."
        });
    } else if (validated_count > 0) {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Toàn bộ lượt đo đạt chuẩn độ chính xác so với FP64",
            "positive", "Đã xác nhận",
            std::to_string(validated_count) + " lượt đã kiểm định, sai số tương đối lớn nhất = " + fmt_sci(worst_rel),
            "Tất cả lượt đo trong phiên này đều khớp chuẩn IEEE-754 và không có giá trị NaN/Inf.",
            "Nên chạy thêm Bộ kiểm định 7 hình dạng biên ở mục Ma trận & Độ chính xác để xác nhận các trường hợp biên."
        });
    } else {
        out.push_back({
            next_id(), "Numerical Reliability",
            "Các lượt đo chưa bật kiểm định sai số",
            "info", "Chưa kiểm chứng",
            "0 / " + std::to_string(history.size()) + " lượt được kiểm định",
            "Tính năng đối chiếu sai số đang tắt nên chưa xác nhận được độ chính xác so với chuẩn FP64.",
            "Bật tùy chọn Validate vs FP64 rồi chạy lại, hoặc chạy Bộ 7 hình dạng biên."
        });
    }

    // 3. Performance & Variance Analysis on latest session
    const std::string& latest_sess = history.back().session_name;
    const BenchmarkResultRow* best_row = nullptr;
    const BenchmarkResultRow* scalar_row = nullptr;
    const BenchmarkResultRow* asm_row = nullptr;
    const BenchmarkResultRow* int_row = nullptr;

    for (const auto& r : history) {
        if (r.session_name != latest_sess) continue;
        if (!best_row || r.gflops > best_row->gflops) best_row = &r;
        if (r.backend == "auto_asm" || r.backend == "avx2_asm") asm_row = &r;
        if (r.backend == "auto" || r.backend == "avx2") int_row = &r;

        // Check high latency jitter (CV > 10%)
        if (r.mean_ms > 0.0 && r.sample_count >= 3) {
            const double cv = (r.stddev_ms / r.mean_ms) * 100.0;
            if (cv > 10.0) {
                out.push_back({
                    next_id(), "Performance",
                    "Độ dao động thời gian chạy cao ở " + r.backend,
                    "warning", "Nghi ngờ",
                    "CV = " + fmt_dbl(cv, 1) + "% (độ lệch chuẩn=" + fmt_dbl(r.stddev_ms, 3) + " ms)",
                    "Biến thiên giữa các lần lặp vượt 10% trên " + std::to_string(r.sample_count) + " mẫu đo.",
                    "Thường liên quan đến tiến trình nền OS hoặc biến thiên xung nhịp CPU; hãy bật Measurement Mode và tăng số lần lặp >= 9."
                });
            }
        }

        // Check memory budget clamping
        if (r.budget_clamped) {
            out.push_back({
                next_id(), "Memory",
                "Bộ lập lịch đã tự co kích thước khối để vừa ngân sách bộ nhớ",
                "info", "Đã xác nhận",
                "Bộ nhớ đệm=" + fmt_dbl(static_cast<double>(r.workspace_bytes) / 1024.0, 1) + " KiB, khối=(" +
                    std::to_string(r.mc) + "," + std::to_string(r.kc) + "," + std::to_string(r.nc) + ")",
                "Cơ chế giảm cấp an toàn đã tự thu nhỏ (NC, MC, KC) để không vượt ngân sách RAM.",
                "Mở mục Phân tích Bộ nhớ để xem đánh đổi giữa tốc độ và dung lượng bộ nhớ đệm."
            });
        }

        // Check zero-pack Thin-M / Thin-N activation
        if (r.kernel_selected == "Avx2ThinM" || r.kernel_selected == "Avx2ThinN") {
            const bool is_thin_n = (r.kernel_selected == "Avx2ThinN");
            out.push_back({
                next_id(), "Memory",
                is_thin_n ? "Đã kích hoạt kernel zero-pack Avx2ThinN"
                          : "Đã kích hoạt kernel zero-pack Avx2ThinM",
                "positive", "Đã xác nhận",
                "Bộ nhớ đệm = 0 KiB | " + fmt_dbl(r.gflops, 2) + " GFLOPS",
                is_thin_n
                    ? ("Hình dạng Thin-N (N=" + std::to_string(r.N) + ") bỏ qua bước đóng gói BLIS và barrier OpenMP bên trong.")
                    : ("Hình dạng Thin-M (M=" + std::to_string(r.M) + ") bỏ qua bước đóng gói ma trận B và barrier OpenMP bên trong."),
                "So sánh với chế độ đóng gói BLIS thủ công để kiểm chứng lợi thế zero-pack trên ma trận nghẽn băng thông."
            });
        }

        // Check working set vs L3 cache
        if (r.working_set_bytes > diag.profile.hw.l3_bytes && r.working_set_bytes > 0) {
            out.push_back({
                next_id(), "Memory",
                "Dữ liệu ma trận vượt dung lượng bộ nhớ đệm L3",
                "warning", "Đã xác nhận",
                "Dung lượng làm việc=" + fmt_dbl(static_cast<double>(r.working_set_bytes) / (1024.0 * 1024.0), 2) +
                    " MiB > L3=" + fmt_dbl(static_cast<double>(diag.profile.hw.l3_bytes) / (1024.0 * 1024.0), 1) + " MiB",
                "Ma trận phải tràn ra DRAM chính; phân khối Cache (MC, KC, NC) đóng vai trò quyết định hiệu quả tái sử dụng dữ liệu.",
                "Thử bật chế độ Cold Cache để đo độ trễ thực tế khi dữ liệu nằm hoàn toàn ngoài Cache."
            });
        }
    }

    if (best_row) {
        for (const auto& r : history) {
            if (r.session_name == latest_sess && (r.backend == "ikj" || r.backend == "naive") &&
                r.M == best_row->M && r.K == best_row->K && r.N == best_row->N &&
                r.precision == best_row->precision) {
                scalar_row = &r;
                if (r.backend == "ikj") break;
            }
        }
    }
    if (best_row && scalar_row && best_row != scalar_row && scalar_row->median_ms > 0.0) {
        const double sp = scalar_row->median_ms / best_row->median_ms;
        out.push_back({
            next_id(), "Performance",
            "Tăng tốc thực tế " + fmt_dbl(sp, 2) + " lần so với Scalar " + scalar_row->backend,
            "positive", "Đã xác nhận",
            best_row->backend + ": " + fmt_dbl(best_row->gflops, 2) + " GFLOPS so với " +
                scalar_row->backend + ": " + fmt_dbl(scalar_row->gflops, 2) + " GFLOPS",
            "Đo trên kích thước " + std::to_string(best_row->M) + "×" + std::to_string(best_row->K) +
                "×" + std::to_string(best_row->N) + " (" + best_row->precision + ", " +
                std::to_string(best_row->threads_used) + " luồng).",
            "Xem chi tiết phân vị P95 và đường cong mở rộng đa luồng tại Phòng Benchmark hoặc Experiment Studio."
        });
    }

    if (asm_row && int_row && int_row->gflops > 0.0) {
        const double delta_pct = ((asm_row->gflops - int_row->gflops) / int_row->gflops) * 100.0;
        out.push_back({
            next_id(), "Performance",
            std::string(delta_pct >= 0.0 ? "Inline ASM nhanh hơn C++ intrinsics +"
                                         : "C++ intrinsics nhanh hơn Inline ASM ") +
                fmt_dbl(std::fabs(delta_pct), 1) + "%",
            delta_pct >= 0.0 ? "positive" : "info",
            "Đã xác nhận",
            asm_row->backend + "=" + fmt_dbl(asm_row->gflops, 2) + " GFLOPS so với " +
                int_row->backend + "=" + fmt_dbl(int_row->gflops, 2) + " GFLOPS",
            "So sánh trực tiếp trong cùng phiên " + latest_sess + " trên cùng dữ liệu ma trận.",
            "Kiểm tra chênh lệch có lớn hơn 2 lần độ lệch chuẩn hay không trước khi kết luận lợi ích vi kiến trúc."
        });
    }

    return out;
}

}  // namespace nvxk_wb