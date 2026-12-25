#include <nvxk/unified.hpp>
#include "http_server.hpp"
#include "../../benchmark/insights/insights_engine.hpp"
#include "../../benchmark/reports/report_exporter.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <thread>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#define NATIVE_SOCK(s) static_cast<SOCKET>(s)
#define CLOSE_SOCK(s) closesocket(static_cast<SOCKET>(s))
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#define NATIVE_SOCK(s) static_cast<int>(s)
#define CLOSE_SOCK(s) close(static_cast<int>(s))
#endif

namespace nvxk_wb {

namespace {
constexpr size_t kMaxBudgetKiB = 16ULL * 1024ULL * 1024ULL;  // 16 GiB cap against size_t overflow
constexpr size_t kMaxBudgetMiB = 16ULL * 1024ULL;            // 16 GiB cap

struct ClientSocketGuard {
    intptr_t sock;
    ~ClientSocketGuard() {
        if (sock >= 0) CLOSE_SOCK(sock);
    }
};

inline size_t clamp_budget_kb_to_bytes(double kb) {
    if (kb <= 0.0) return 0;
    const double clamped = std::min(kb, static_cast<double>(kMaxBudgetKiB));
    return static_cast<size_t>(clamped) * 1024ULL;
}

inline size_t clamp_budget_mb_to_bytes(double mb) {
    if (mb <= 0.0) return 0;
    const double clamped = std::min(mb, static_cast<double>(kMaxBudgetMiB));
    return static_cast<size_t>(clamped) * 1024ULL * 1024ULL;
}

inline std::string extract_header_value(const std::string& lower_hdrs, const std::string& key_colon) {
    size_t pos = 0;
    while ((pos = lower_hdrs.find(key_colon, pos)) != std::string::npos) {
        if (pos == 0 || lower_hdrs[pos - 1] == '\n') {
            size_t vstart = pos + key_colon.size();
            while (vstart < lower_hdrs.size() && (lower_hdrs[vstart] == ' ' || lower_hdrs[vstart] == '\t')) ++vstart;
            size_t vend = lower_hdrs.find("\r\n", vstart);
            if (vend == std::string::npos) vend = lower_hdrs.size();
            return lower_hdrs.substr(vstart, vend - vstart);
        }
        pos += key_colon.size();
    }
    return {};
}

}  // namespace

namespace {

bool is_loopback_host_name(const std::string& host) {
    return host == "127.0.0.1" || host == "localhost" || host == "[::1]";
}

bool is_decimal_port(const std::string& text, unsigned long& out_port) {
    if (text.empty()) return false;
    for (const char c : text) {
        if (c < '0' || c > '9') return false;
    }
    errno = 0;
    char* endp = nullptr;
    const unsigned long value = std::strtoul(text.c_str(), &endp, 10);
    if (errno != 0 || endp == text.c_str() || *endp != '\0' || value > 65535UL) return false;
    out_port = value;
    return true;
}

// Splits "host[:port]" (IPv6 literals keep their brackets) without accepting
// userinfo, paths, or anything else that could smuggle a different authority.
bool split_authority(const std::string& authority, std::string& out_host,
                     std::string& out_port) {
    out_host.clear();
    out_port.clear();
    if (authority.empty()) return false;
    if (authority.find_first_of("@/?#\\") != std::string::npos) return false;
    if (authority.front() == '[') {
        const size_t close = authority.find(']');
        if (close == std::string::npos) return false;
        out_host = authority.substr(0, close + 1);
        const std::string rest = authority.substr(close + 1);
        if (!rest.empty()) {
            if (rest.front() != ':') return false;
            out_port = rest.substr(1);
        }
        return true;
    }
    const size_t colon = authority.rfind(':');
    if (colon != std::string::npos) {
        out_host = authority.substr(0, colon);
        out_port = authority.substr(colon + 1);
    } else {
        out_host = authority;
    }
    return out_host.find(':') == std::string::npos;
}

}  // namespace

bool is_allowed_local_host(const std::string& host) {
    if (host.empty()) return true;
    std::string lower = host;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::string name;
    std::string port;
    if (!split_authority(lower, name, port)) return false;
    if (!port.empty()) {
        unsigned long parsed = 0;
        if (!is_decimal_port(port, parsed)) return false;
    }
    return is_loopback_host_name(name);
}

bool is_allowed_local_origin(const std::string& origin, uint16_t port) {
    if (origin.empty()) return true;  // non-browser clients do not send Origin
    std::string lower = origin;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const std::string scheme = "http://";
    if (lower.compare(0, scheme.size(), scheme) != 0) return false;
    std::string name;
    std::string port_text;
    if (!split_authority(lower.substr(scheme.size()), name, port_text)) return false;
    if (!is_loopback_host_name(name)) return false;
    if (port_text.empty()) return port == 80;
    unsigned long parsed = 0;
    if (!is_decimal_port(port_text, parsed)) return false;
    return parsed == static_cast<unsigned long>(port);
}


namespace {

std::string fmt_num(double v) {
    if (!std::isfinite(v)) return "null";
    std::ostringstream oss;
    oss << std::setprecision(8) << v;
    return oss.str();
}

// RFC 8259 compliant lightweight recursive-descent JSON parser (fixes CRIT-01)
struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    bool bool_val = false;
    double num_val = 0.0;
    std::string str_val;
    std::vector<JsonValue> arr_val;
    std::map<std::string, JsonValue> obj_val;
};

class JsonParser {
public:
    explicit JsonParser(const std::string& src) : s_(src), pos_(0) {}

    bool parse(JsonValue& out) {
        skip_ws();
        if (!parse_value(out, 0)) return false;
        return true;
    }

private:
    const std::string& s_;
    size_t pos_;

    void skip_ws() {
        while (pos_ < s_.size() &&
               (s_[pos_] == ' ' || s_[pos_] == '\t' || s_[pos_] == '\r' || s_[pos_] == '\n')) {
            ++pos_;
        }
    }

    bool parse_value(JsonValue& out, int depth) {
        if (depth > 32) return false;
        skip_ws();
        if (pos_ >= s_.size()) return false;
        const char c = s_[pos_];
        if (c == '{') return parse_object(out, depth + 1);
        if (c == '[') return parse_array(out, depth + 1);
        if (c == '"') {
            out.type = JsonValue::Type::String;
            return parse_string(out.str_val);
        }
        if (c == 't' && s_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            out.type = JsonValue::Type::Bool;
            out.bool_val = true;
            return true;
        }
        if (c == 'f' && s_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            out.type = JsonValue::Type::Bool;
            out.bool_val = false;
            return true;
        }
        if (c == 'n' && s_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            out.type = JsonValue::Type::Null;
            return true;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            char* endp = nullptr;
            const double v = std::strtod(s_.c_str() + pos_, &endp);
            if (endp == s_.c_str() + pos_ || !std::isfinite(v)) return false;
            pos_ = static_cast<size_t>(endp - s_.c_str());
            out.type = JsonValue::Type::Number;
            out.num_val = v;
            return true;
        }
        return false;
    }

    bool parse_string(std::string& out) {
        if (pos_ >= s_.size() || s_[pos_] != '"') return false;
        ++pos_;
        out.clear();
        while (pos_ < s_.size()) {
            const char c = s_[pos_++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos_ >= s_.size()) return false;
                const char esc = s_[pos_++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4 > s_.size()) return false;
                        unsigned code = 0;
                        for (int k = 0; k < 4; ++k) {
                            char h = s_[pos_++];
                            code <<= 4;
                            if (h >= '0' && h <= '9') code |= static_cast<unsigned>(h - '0');
                            else if (h >= 'a' && h <= 'f') code |= static_cast<unsigned>(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') code |= static_cast<unsigned>(h - 'A' + 10);
                            else return false;
                        }
                        if (code < 0x80) out.push_back(static_cast<char>(code));
                        else out.push_back('?');
                        break;
                    }
                    default: out.push_back(esc); break;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parse_array(JsonValue& out, int depth) {
        if (s_[pos_] != '[') return false;
        ++pos_;
        out.type = JsonValue::Type::Array;
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == ']') { ++pos_; return true; }
        while (pos_ < s_.size()) {
            JsonValue elem;
            if (!parse_value(elem, depth)) return false;
            out.arr_val.push_back(std::move(elem));
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == ',') { ++pos_; continue; }
            if (pos_ < s_.size() && s_[pos_] == ']') { ++pos_; return true; }
            return false;
        }
        return false;
    }

    bool parse_object(JsonValue& out, int depth) {
        if (s_[pos_] != '{') return false;
        ++pos_;
        out.type = JsonValue::Type::Object;
        skip_ws();
        if (pos_ < s_.size() && s_[pos_] == '}') { ++pos_; return true; }
        while (pos_ < s_.size()) {
            skip_ws();
            std::string key;
            if (!parse_string(key)) return false;
            skip_ws();
            if (pos_ >= s_.size() || s_[pos_] != ':') return false;
            ++pos_;
            JsonValue val;
            if (!parse_value(val, depth)) return false;
            out.obj_val[std::move(key)] = std::move(val);
            skip_ws();
            if (pos_ < s_.size() && s_[pos_] == ',') { ++pos_; continue; }
            if (pos_ < s_.size() && s_[pos_] == '}') { ++pos_; return true; }
            return false;
        }
        return false;
    }
};

const JsonValue* json_find_field(const JsonValue& root, const std::string& key) {
    if (root.type != JsonValue::Type::Object) return nullptr;
    auto it = root.obj_val.find(key);
    return (it != root.obj_val.end()) ? &it->second : nullptr;
}

bool parse_json_object(const std::string& body, JsonValue& out) {
    JsonParser parser(body);
    if (!parser.parse(out) || out.type != JsonValue::Type::Object) {
        return false;
    }
    return true;
}

struct JsonFieldSpec {
    const char* key;
    JsonValue::Type type;
    bool required;
};

bool validate_json_payload(const JsonValue& root,
                           std::initializer_list<JsonFieldSpec> spec,
                           std::string& out_error) {
    for (const JsonFieldSpec& field : spec) {
        const JsonValue* value = json_find_field(root, field.key);
        if (value == nullptr) {
            if (field.required) {
                out_error = std::string("Missing required field '") + field.key + "'";
                return false;
            }
            continue;
        }
        if (value->type != field.type) {
            out_error = std::string("Field '") + field.key + "' has an invalid type";
            return false;
        }
    }
    return true;
}

std::string json_error_response(const std::string& message) {
    return "{\"ok\":false,\"error\":\"" + json_escape(message) + "\"}";
}

std::string json_get_string(const JsonValue& root, const std::string& key, const std::string& def = "") {
    const JsonValue* v = json_find_field(root, key);
    if (!v || v->type != JsonValue::Type::String) return def;
    return v->str_val;
}

double json_get_number(const JsonValue& root, const std::string& key, double def = 0.0) {
    const JsonValue* v = json_find_field(root, key);
    if (!v || v->type != JsonValue::Type::Number || !std::isfinite(v->num_val)) return def;
    return v->num_val;
}

bool json_get_bool(const JsonValue& root, const std::string& key, bool def = false) {
    const JsonValue* v = json_find_field(root, key);
    if (!v || v->type != JsonValue::Type::Bool) return def;
    return v->bool_val;
}

std::vector<std::string> json_get_string_array(const JsonValue& root, const std::string& key) {
    std::vector<std::string> res;
    const JsonValue* v = json_find_field(root, key);
    if (!v || v->type != JsonValue::Type::Array) return res;
    for (const auto& elem : v->arr_val) {
        if (elem.type == JsonValue::Type::String) res.push_back(elem.str_val);
    }
    return res;
}

std::vector<double> json_get_number_array(const JsonValue& root, const std::string& key) {
    std::vector<double> res;
    const JsonValue* v = json_find_field(root, key);
    if (!v || v->type != JsonValue::Type::Array) return res;
    for (const auto& elem : v->arr_val) {
        if (elem.type == JsonValue::Type::Number && std::isfinite(elem.num_val)) {
            res.push_back(elem.num_val);
        }
    }
    return res;
}

std::string serialize_validation(const ValidationMetrics& v) {
    std::ostringstream o;
    o << "{"
      << "\"executed\":" << (v.executed ? "true" : "false") << ","
      << "\"passed\":" << (v.passed ? "true" : "false") << ","
      << "\"max_abs_error\":" << fmt_num(v.max_abs_error) << ","
      << "\"max_rel_error\":" << fmt_num(v.max_rel_error) << ","
      << "\"rmse\":" << fmt_num(v.rmse) << ","
      << "\"nan_inf_count\":" << v.nan_inf_count << ","
      << "\"abs_tol\":" << fmt_num(v.abs_tol) << ","
      << "\"rel_tol\":" << fmt_num(v.rel_tol) << ","
      << "\"reference_backend\":\"" << json_escape(v.reference_backend) << "\","
      << "\"precision\":\"" << json_escape(v.precision) << "\","
      << "\"seed\":" << v.seed << ","
      << "\"M\":" << v.M << ",\"K\":" << v.K << ",\"N\":" << v.N << ","
      << "\"heatmap_rows\":" << v.heatmap_rows << ","
      << "\"heatmap_cols\":" << v.heatmap_cols << ","
      << "\"error_heatmap\":[";
    for (size_t i = 0; i < v.error_heatmap.size(); ++i) {
        if (i) o << ",";
        o << fmt_num(v.error_heatmap[i]);
    }
    o << "],\"failure_detail\":\"" << json_escape(v.failure_detail) << "\"}";
    return o.str();
}

std::string serialize_telemetry(const SystemTelemetrySnapshot& t) {
    std::ostringstream o;
    o << "{"
      << "\"cpu_util_available\":" << (t.cpu_util_available ? "true" : "false") << ","
      << "\"cpu_util_percent\":" << fmt_num(t.cpu_util_percent) << ","
      << "\"sampling_window_ms\":" << fmt_num(t.sampling_window_ms) << ","
      << "\"per_core_util_percent\":[";
    for (size_t i = 0; i < t.per_core_util_percent.size(); ++i) {
        if (i) o << ",";
        o << fmt_num(t.per_core_util_percent[i]);
    }
    o << "],"
      << "\"memory_available\":" << (t.memory_available ? "true" : "false") << ","
      << "\"process_rss_bytes\":" << t.process_rss_bytes << ","
      << "\"process_peak_rss_bytes\":" << t.process_peak_rss_bytes << ","
      << "\"system_total_ram_bytes\":" << t.system_total_ram_bytes << ","
      << "\"system_avail_ram_bytes\":" << t.system_avail_ram_bytes << ","
      << "\"hw_counters_available\":" << (t.hw_counters_available ? "true" : "false") << ","
      << "\"hw_counters_note\":\"" << json_escape(t.hw_counters_note) << "\""
      << "}";
    return o.str();
}

std::string serialize_pulse_sample(const EnginePulseSample& p) {
    std::ostringstream o;
    o << "{"
      << "\"timestamp_ms\":" << p.timestamp_ms << ","
      << "\"engine_state\":\"" << json_escape(p.engine_state) << "\","
      << "\"cpu_util_available\":" << (p.cpu_util_available ? "true" : "false") << ","
      << "\"cpu_util_percent\":" << fmt_num(p.cpu_util_percent) << ","
      << "\"per_core_util_percent\":[";
    for (size_t i = 0; i < p.per_core_util_percent.size(); ++i) {
        if (i) o << ",";
        o << fmt_num(p.per_core_util_percent[i]);
    }
    o << "],"
      << "\"active_threads\":" << p.active_threads << ","
      << "\"live_gflops\":" << fmt_num(p.live_gflops) << ","
      << "\"live_bandwidth_gbs\":" << fmt_num(p.live_bandwidth_gbs) << ","
      << "\"process_rss_bytes\":" << p.process_rss_bytes << ","
      << "\"process_peak_rss_bytes\":" << p.process_peak_rss_bytes << ","
      << "\"system_avail_ram_bytes\":" << p.system_avail_ram_bytes << ","
      << "\"active_workspace_bytes\":" << p.active_workspace_bytes << ","
      << "\"active_working_set_bytes\":" << p.active_working_set_bytes
      << "}";
    return o.str();
}

std::string serialize_simd_row(const SimdKernelBenchRow& r) {
    std::ostringstream o;
    o << "{"
      << "\"kernel_name\":\"" << json_escape(r.kernel_name) << "\","
      << "\"category\":\"" << json_escape(r.category) << "\","
      << "\"elems\":" << r.elems << ","
      << "\"active_target\":\"" << json_escape(r.active_target) << "\","
      << "\"lanes_f32\":" << r.lanes_f32 << ","
      << "\"simd_ms\":" << fmt_num(r.simd_ms) << ","
      << "\"scalar_ms\":" << fmt_num(r.scalar_ms) << ","
      << "\"speedup\":" << fmt_num(r.speedup) << ","
      << "\"gb_s\":" << fmt_num(r.gb_s) << ","
      << "\"gflops\":" << fmt_num(r.gflops) << ","
      << "\"max_abs_error\":" << fmt_num(r.max_abs_error) << ","
      << "\"passed\":" << (r.passed ? "true" : "false")
      << "}";
    return o.str();
}

std::string serialize_runtime_config(const nvxk::RuntimeConfig& cfg) {
    std::ostringstream o;
    o << "{"
      << "\"gemm_backend\":\"" << json_escape(nvxk::backend_kind_name(cfg.gemm_backend)) << "\","
      << "\"vector_backend\":\"" << json_escape(nvxk::backend_kind_name(cfg.vector_backend)) << "\","
      << "\"max_threads\":" << cfg.max_threads << ","
      << "\"memory_budget_bytes\":" << cfg.memory_budget_bytes << ","
      << "\"memory_budget_mb\":" << (cfg.memory_budget_bytes / (1024 * 1024)) << ","
      << "\"enable_hwloc_affinity\":" << (cfg.enable_hwloc_affinity ? "true" : "false") << ","
      << "\"enable_trace\":" << (cfg.enable_trace ? "true" : "false") << ","
      << "\"small_gemm_flops_threshold\":" << fmt_num(cfg.small_gemm_flops_threshold) << ","
      << "\"blis_gemm_flops_threshold\":" << fmt_num(cfg.blis_gemm_flops_threshold) << ","
      << "\"highway_min_elems_threshold\":" << cfg.highway_min_elems_threshold
      << "}";
    return o.str();
}

std::string serialize_diagnostics(const DiagnosticsReport& d) {
    std::ostringstream o;
    o << "{"
      << "\"os_name\":\"" << json_escape(d.os_name) << "\","
      << "\"compiler_name\":\"" << json_escape(d.compiler_name) << "\","
      << "\"cpp_standard\":\"" << json_escape(d.cpp_standard) << "\","
      << "\"openmp_enabled\":" << (d.openmp_enabled ? "true" : "false") << ","
      << "\"openmp_max_threads\":" << d.openmp_max_threads << ","
      << "\"hw\":{"
      << "\"vendor\":\"" << json_escape(d.profile.hw.vendor) << "\","
      << "\"brand\":\"" << json_escape(d.profile.hw.brand) << "\","
      << "\"physical_cores\":" << d.profile.hw.physical_cores << ","
      << "\"logical_threads\":" << d.profile.hw.logical_threads << ","
      << "\"l1d_bytes\":" << d.profile.hw.l1d_bytes << ","
      << "\"l2_bytes\":" << d.profile.hw.l2_bytes << ","
      << "\"l3_bytes\":" << d.profile.hw.l3_bytes << ","
      << "\"has_avx2\":" << (d.profile.hw.has_avx2 ? "true" : "false") << ","
      << "\"has_fma\":" << (d.profile.hw.has_fma ? "true" : "false") << ","
      << "\"has_avx512f\":" << (d.profile.hw.has_avx512f ? "true" : "false") << ","
      << "\"has_neon\":" << (d.profile.hw.has_neon ? "true" : "false")
      << "},"
      << "\"profile\":{"
      << "\"calibrated\":" << (d.profile.calibrated ? "true" : "false") << ","
      << "\"peak_gflops_1t\":" << fmt_num(d.profile.peak_gflops_1t) << ","
      << "\"mem_bandwidth_gbs\":" << fmt_num(d.profile.mem_bandwidth_gbs) << ","
      << "\"omp_fork_overhead_us\":" << fmt_num(d.profile.omp_fork_overhead_us) << ","
      << "\"omp_barrier_overhead_us\":" << fmt_num(d.profile.omp_barrier_overhead_us) << ","
      << "\"smt_efficiency\":" << fmt_num(d.profile.smt_efficiency)
      << "},"
      << "\"isa_matrix\":[";
    for (size_t i = 0; i < d.isa_matrix.size(); ++i) {
        const auto& f = d.isa_matrix[i];
        if (i) o << ",";
        o << "{"
          << "\"feature_name\":\"" << json_escape(f.feature_name) << "\","
          << "\"cpu_supports\":" << (f.cpu_supports ? "true" : "false") << ","
          << "\"compiler_supports\":" << (f.compiler_supports ? "true" : "false") << ","
          << "\"binary_contains\":" << (f.binary_contains ? "true" : "false") << ","
          << "\"runtime_dispatch_selected\":" << (f.runtime_dispatch_selected ? "true" : "false") << ","
          << "\"execution_verified\":" << (f.execution_verified ? "true" : "false") << ","
          << "\"notes\":\"" << json_escape(f.notes) << "\""
          << "}";
    }
    o << "],\"telemetry\":" << serialize_telemetry(d.telemetry) << "}";
    return o.str();
}

std::string serialize_row(const BenchmarkResultRow& r) {
    std::ostringstream o;
    o << "{"
      << "\"id\":" << r.id << ","
      << "\"timestamp_iso\":\"" << json_escape(r.timestamp_iso) << "\","
      << "\"session_name\":\"" << json_escape(r.session_name) << "\","
      << "\"function_name\":\"" << json_escape(r.function_name) << "\","
      << "\"backend\":\"" << json_escape(r.backend) << "\","
      << "\"kernel_selected\":\"" << json_escape(r.kernel_selected) << "\","
      << "\"precision\":\"" << json_escape(r.precision) << "\","
      << "\"M\":" << r.M << ",\"K\":" << r.K << ",\"N\":" << r.N << ","
      << "\"threads_requested\":" << r.threads_requested << ","
      << "\"threads_used\":" << r.threads_used << ","
      << "\"sample_count\":" << r.sample_count << ","
      << "\"total_calls\":" << r.total_calls << ","
      << "\"min_ms\":" << fmt_num(r.min_ms) << ","
      << "\"median_ms\":" << fmt_num(r.median_ms) << ","
      << "\"mean_ms\":" << fmt_num(r.mean_ms) << ","
      << "\"total_ms\":" << fmt_num(r.total_ms) << ","
      << "\"stddev_ms\":" << fmt_num(r.stddev_ms) << ","
      << "\"p95_ms\":" << fmt_num(r.p95_ms) << ","
      << "\"p99_ms\":" << fmt_num(r.p99_ms) << ","
      << "\"p99_reliable\":" << (r.p99_reliable ? "true" : "false") << ","
      << "\"gflops\":" << fmt_num(r.gflops) << ","
      << "\"ops_per_sec\":" << fmt_num(r.ops_per_sec) << ","
      << "\"speedup_vs_baseline\":" << fmt_num(r.speedup_vs_baseline) << ","
      << "\"has_baseline\":" << (r.has_baseline ? "true" : "false") << ","
      << "\"workspace_bytes\":" << r.workspace_bytes << ","
      << "\"working_set_bytes\":" << r.working_set_bytes << ","
      << "\"measured_bandwidth_gbs\":" << fmt_num(r.measured_bandwidth_gbs) << ","
      << "\"budget_clamped\":" << (r.budget_clamped ? "true" : "false") << ","
      << "\"smt_l2_shared\":" << (r.smt_l2_shared ? "true" : "false") << ","
      << "\"cold_cache\":" << (r.cold_cache ? "true" : "false") << ","
      << "\"measurement_mode\":" << (r.measurement_mode ? "true" : "false") << ","
      << "\"plan_reason\":\"" << json_escape(r.plan_reason) << "\","
      << "\"mc\":" << r.mc << ",\"kc\":" << r.kc << ",\"nc\":" << r.nc << ","
      << "\"axis\":\"" << json_escape(r.axis) << "\","
      << "\"validation\":" << serialize_validation(r.validation) << ","
      << "\"raw_samples_ms\":[";
    for (size_t i = 0; i < r.raw_samples_ms.size(); ++i) {
        if (i) o << ",";
        o << fmt_num(r.raw_samples_ms[i]);
    }
    o << "]}";
    return o.str();
}

std::string serialize_job_status(const JobStatus& s) {
    std::ostringstream o;
    o << "{"
      << "\"running\":" << (s.running ? "true" : "false") << ","
      << "\"cancelled\":" << (s.cancelled ? "true" : "false") << ","
      << "\"progress\":" << fmt_num(s.progress) << ","
      << "\"current_step\":\"" << json_escape(s.current_step) << "\","
      << "\"last_error\":\"" << json_escape(s.last_error) << "\","
      << "\"session_name\":\"" << json_escape(s.session_name) << "\","
      << "\"measurement_mode\":" << (s.measurement_mode ? "true" : "false") << ","
      << "\"engine_state\":\"" << json_escape(s.engine_state) << "\""
      << "}";
    return o.str();
}

std::string read_file_bytes(const std::string& path, bool& ok) {
    std::ifstream in(path, std::ios::binary);
    if (!in) { ok = false; return ""; }
    std::ostringstream oss;
    oss << in.rdbuf();
    ok = true;
    return oss.str();
}

// Resolves a user-supplied CSV name inside results_dir and guarantees the
// canonical target stays below that directory (no ../, absolute paths,
// symlink escapes, or non-CSV files).
bool resolve_results_csv_path(const std::string& results_dir,
                              const std::string& requested,
                              std::string& out_path,
                              std::string& out_error) {
    namespace fs = std::filesystem;
    out_path.clear();
    if (requested.empty()) {
        out_error = "Missing CSV file name";
        return false;
    }
    for (const unsigned char c : requested) {
        // '\\' is a path separator on Windows but an ordinary character on
        // POSIX, where "..\\secret.csv" would otherwise pass as a plain file
        // name inside the results directory. Reject it on every platform so
        // the confinement rule does not depend on the host OS.
        if (c < 0x20 || c == 0x7f || c == '\\') {
            out_error = "Invalid CSV file name";
            return false;
        }
    }
    std::error_code ec;
    const fs::path root = fs::weakly_canonical(fs::path(results_dir), ec);
    if (ec) {
        out_error = "Results directory is not accessible";
        return false;
    }
    const fs::path candidate = fs::weakly_canonical(root / fs::path(requested), ec);
    if (ec) {
        out_error = "Invalid CSV file path";
        return false;
    }
    std::string ext = candidate.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext != ".csv") {
        out_error = "Only .csv files can be imported";
        return false;
    }
    const fs::path relative = candidate.lexically_relative(root);
    auto it = relative.begin();
    if (relative.empty() || it == relative.end() || *it == ".." || it->is_absolute()) {
        out_error = "CSV path escapes the results directory";
        return false;
    }
    out_path = candidate.string();
    return true;
}

}  // namespace

WorkbenchHttpServer::WorkbenchHttpServer(WorkbenchEngine& engine,
                                         std::string ui_root_dir,
                                         std::string results_dir)
    : engine_(engine),
      ui_root_dir_(std::move(ui_root_dir)),
      results_dir_(std::move(results_dir)) {}

WorkbenchHttpServer::~WorkbenchHttpServer() {
    stop();
}

std::string WorkbenchHttpServer::handle_api_request(const std::string& method,
                                                    const std::string& path,
                                                    const std::string& body,
                                                    int& out_status_code,
                                                    std::string& out_content_type) {
    out_status_code = 200;
    out_content_type = "application/json; charset=utf-8";

    JsonValue jbody;
    if (method == "POST" && !body.empty() && !parse_json_object(body, jbody)) {
        out_status_code = 400;
        return json_error_response("Invalid JSON payload: expected a JSON object");
    }

    if (method == "GET" && (path == "/" || path == "/index.html")) {
        bool ok = false;
        std::string html = read_file_bytes(ui_root_dir_ + "/index.html", ok);
        if (!ok) {
            out_status_code = 404;
            out_content_type = "text/plain";
            return "UI file not found at " + ui_root_dir_ + "/index.html";
        }
        out_content_type = "text/html; charset=utf-8";
        return html;
    }

    if (method == "GET" && path == "/api/v5/ecosystem") {
        const auto& topo = nvxk::topology::cached_topology();
        const auto simd = nvxk::simd::query_info();
        const auto blis = nvxk::blas::query_info();
        const auto cfg = nvxk::get_runtime_config();
        std::ostringstream js;
        js << "{\"version\":\"" << json_escape(NVXK_UNIFIED_VERSION_STRING) << "\","
           << "\"topology\":{\"backend\":\"" << json_escape(topo.backend_name) << "\","
           << "\"hwloc_active\":" << (topo.hwloc_active ? "true" : "false") << ","
           << "\"packages\":" << topo.packages << ","
           << "\"physical_cores\":" << topo.physical_cores << ","
           << "\"logical_pus\":" << topo.logical_pus << ","
           << "\"numa_nodes\":" << topo.numa_nodes << ","
           << "\"l1d_kib\":" << (topo.l1d_bytes / 1024) << ","
           << "\"l2_kib\":" << (topo.l2_bytes / 1024) << ","
           << "\"l3_kib\":" << (topo.l3_bytes / 1024) << ","
           << "\"affinity_supported\":" << (topo.affinity_supported ? "true" : "false") << "},"
           << "\"simd\":{\"backend\":\"" << json_escape(simd.backend_name) << "\","
           << "\"highway_active\":" << (simd.highway_active ? "true" : "false") << ","
           << "\"active_target\":\"" << json_escape(simd.active_target) << "\","
           << "\"lanes_f32\":" << simd.lanes_f32 << ","
           << "\"lanes_f64\":" << simd.lanes_f64 << "},"
           << "\"blis\":{\"compiled_in\":" << (blis.compiled_in ? "true" : "false") << ","
           << "\"available\":" << (blis.available ? "true" : "false") << ","
           << "\"version\":\"" << json_escape(blis.version) << "\"},"
           << "\"policy\":{\"gemm_backend\":\"" << json_escape(nvxk::backend_kind_name(cfg.gemm_backend)) << "\","
           << "\"vector_backend\":\"" << json_escape(nvxk::backend_kind_name(cfg.vector_backend)) << "\","
           << "\"hwloc_affinity\":" << (cfg.enable_hwloc_affinity ? "true" : "false") << "}}";
        return js.str();
    }

    if (method == "GET" && path == "/api/state") {
        const DiagnosticsReport diag = collect_diagnostics_report();
        const auto backends = list_implemented_backends();
        const auto history = engine_.get_history();
        const auto insights = generate_engineering_insights(diag, history);
        const JobStatus status = engine_.get_status();

        std::ostringstream o;
        o << "{\"version\":\"" << XK_version_string() << "\","
          << "\"unified_version\":\"" << NVXK_UNIFIED_VERSION_STRING << "\","
          << "\"diagnostics\":" << serialize_diagnostics(diag) << ","
          << "\"status\":" << serialize_job_status(status) << ","
          << "\"config\":" << serialize_runtime_config(nvxk::get_runtime_config()) << ","
          << "\"backends\":[";
        for (size_t i = 0; i < backends.size(); ++i) {
            if (i) o << ",";
            o << "{"
              << "\"id\":\"" << json_escape(backends[i].id) << "\","
              << "\"display_name\":\"" << json_escape(backends[i].display_name) << "\","
              << "\"category\":\"" << json_escape(backends[i].category) << "\","
              << "\"supported_precisions\":\"" << json_escape(backends[i].supported_precisions) << "\","
              << "\"available\":" << (backends[i].available ? "true" : "false") << ","
              << "\"availability_note\":\"" << json_escape(backends[i].availability_note) << "\""
              << "}";
        }
        o << "],\"history\":[";
        for (size_t i = 0; i < history.size(); ++i) {
            if (i) o << ",";
            o << serialize_row(history[i]);
        }
        o << "],\"insights\":[";
        for (size_t i = 0; i < insights.size(); ++i) {
            const auto& ins = insights[i];
            if (i) o << ",";
            o << "{"
              << "\"id\":\"" << json_escape(ins.id) << "\","
              << "\"category\":\"" << json_escape(ins.category) << "\","
              << "\"title\":\"" << json_escape(ins.title) << "\","
              << "\"severity\":\"" << json_escape(ins.severity) << "\","
              << "\"confidence\":\"" << json_escape(ins.confidence) << "\","
              << "\"supporting_measurement\":\"" << json_escape(ins.supporting_measurement) << "\","
              << "\"evidence\":\"" << json_escape(ins.evidence) << "\","
              << "\"suggested_investigation\":\"" << json_escape(ins.suggested_investigation) << "\""
              << "}";
        }
        o << "]}";
        return o.str();
    }

    if (method == "GET" && path == "/api/telemetry") {
        const JobStatus status = engine_.get_status();
        // In Measurement Mode while running, skip OS sampling to minimize perturbation
        if (status.running && status.measurement_mode) {
            std::ostringstream o;
            o << "{\"status\":" << serialize_job_status(status) << ",\"telemetry_paused\":true}";
            return o.str();
        }
        const SystemTelemetrySnapshot t = sample_system_telemetry();
        const EnginePulseSample pulse = engine_.record_pulse_sample(t);
        std::ostringstream o;
        o << "{\"status\":" << serialize_job_status(status)
          << ",\"telemetry_paused\":false"
          << ",\"telemetry\":" << serialize_telemetry(t)
          << ",\"pulse\":" << serialize_pulse_sample(pulse) << "}";
        return o.str();
    }

    if (method == "GET" && path == "/api/pulse/history") {
        const auto samples = engine_.get_pulse_history();
        std::ostringstream o;
        o << "{\"samples\":[";
        for (size_t i = 0; i < samples.size(); ++i) {
            if (i) o << ",";
            o << serialize_pulse_sample(samples[i]);
        }
        o << "]}";
        return o.str();
    }

    if (method == "GET" && path == "/api/config") {
        return "{\"ok\":true,\"config\":" + serialize_runtime_config(nvxk::get_runtime_config()) + "}";
    }

    if (method == "POST" && path == "/api/config") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"gemm_backend", JsonValue::Type::String, false},
                                    {"vector_backend", JsonValue::Type::String, false},
                                    {"max_threads", JsonValue::Type::Number, false},
                                    {"memory_budget_mb", JsonValue::Type::Number, false},
                                    {"enable_hwloc_affinity", JsonValue::Type::Bool, false},
                                    {"enable_trace", JsonValue::Type::Bool, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        auto cfg = nvxk::get_runtime_config();
        const std::string gbk = json_get_string(jbody, "gemm_backend", "");
        if (!gbk.empty()) cfg.gemm_backend = nvxk::parse_backend_kind(gbk);
        const std::string vbk = json_get_string(jbody, "vector_backend", "");
        if (!vbk.empty()) cfg.vector_backend = nvxk::parse_backend_kind(vbk);
        if (json_find_field(jbody, "max_threads") != nullptr) {
            cfg.max_threads = std::max(0, static_cast<int>(json_get_number(jbody, "max_threads", cfg.max_threads)));
        }
        if (json_find_field(jbody, "memory_budget_mb") != nullptr) {
            const size_t mb = static_cast<size_t>(std::max(1.0, std::min(4096.0, json_get_number(jbody, "memory_budget_mb", 64.0))));
            cfg.memory_budget_bytes = mb * 1024 * 1024;
        }
        if (json_find_field(jbody, "enable_hwloc_affinity") != nullptr) {
            cfg.enable_hwloc_affinity = json_get_bool(jbody, "enable_hwloc_affinity", cfg.enable_hwloc_affinity);
        }
        if (json_find_field(jbody, "enable_trace") != nullptr) {
            cfg.enable_trace = json_get_bool(jbody, "enable_trace", cfg.enable_trace);
        }
        nvxk::set_runtime_config(cfg);
        engine_.add_log("INFO", std::string("Updated RuntimeConfig: gemm=") + nvxk::backend_kind_name(cfg.gemm_backend) +
                        ", vec=" + nvxk::backend_kind_name(cfg.vector_backend) +
                        ", max_threads=" + std::to_string(cfg.max_threads) +
                        ", budget=" + std::to_string(cfg.memory_budget_bytes / (1024 * 1024)) + "MB");
        return "{\"ok\":true,\"config\":" + serialize_runtime_config(cfg) + "}";
    }

    if (method == "POST" && path == "/api/config/reset") {
        nvxk::RuntimeConfig def_cfg;
        nvxk::set_runtime_config(def_cfg);
        engine_.add_log("INFO", "RuntimeConfig reset to defaults.");
        return "{\"ok\":true,\"config\":" + serialize_runtime_config(nvxk::get_runtime_config()) + "}";
    }

    if (method == "POST" && path == "/api/simd/benchmark") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"n", JsonValue::Type::Number, false},
                                    {"runs", JsonValue::Type::Number, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const size_t n = static_cast<size_t>(std::max(256.0, json_get_number(jbody, "n", 65536)));
        const int runs = static_cast<int>(std::max(1.0, json_get_number(jbody, "runs", 5)));
        std::string err;
        auto rows = engine_.run_simd_benchmark(n, runs, err);
        if (!err.empty()) {
            out_status_code = 409;
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        std::ostringstream o;
        o << "{\"ok\":true,\"results\":[";
        for (size_t i = 0; i < rows.size(); ++i) {
            if (i) o << ",";
            o << serialize_simd_row(rows[i]);
        }
        o << "]}";
        return o.str();
    }

    if (method == "GET" && path == "/api/simd/results") {
        const auto rows = engine_.get_last_simd_results();
        const auto sinfo = nvxk::simd::query_info();
        std::ostringstream o;
        o << "{\"ok\":true,\"active_target\":\"" << json_escape(sinfo.active_target)
          << "\",\"lanes_f32\":" << sinfo.lanes_f32
          << ",\"lanes_f64\":" << sinfo.lanes_f64
          << ",\"highway_active\":" << (sinfo.highway_active ? "true" : "false")
          << ",\"results\":[";
        for (size_t i = 0; i < rows.size(); ++i) {
            if (i) o << ",";
            o << serialize_simd_row(rows[i]);
        }
        o << "]}";
        return o.str();
    }

    if (method == "POST" && path == "/api/calibrate") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"budget_ms", JsonValue::Type::Number, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const double budget_ms = json_get_number(jbody, "budget_ms", 200.0);
        XK_HardwareProfile prof;
        std::string err;
        if (!engine_.run_calibration(budget_ms, prof, err)) {
            out_status_code = 409;
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        return "{\"ok\":true,\"peak_gflops_1t\":" + fmt_num(prof.peak_gflops_1t) +
               ",\"mem_bandwidth_gbs\":" + fmt_num(prof.mem_bandwidth_gbs) +
               ",\"omp_fork_overhead_us\":" + fmt_num(prof.omp_fork_overhead_us) + "}";
    }

    if (method == "POST" && path == "/api/plan") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"M", JsonValue::Type::Number, true},
                                    {"K", JsonValue::Type::Number, true},
                                    {"N", JsonValue::Type::Number, true},
                                    {"precision", JsonValue::Type::String, false},
                                    {"backend", JsonValue::Type::String, false},
                                    {"threads", JsonValue::Type::Number, false},
                                    {"budget_kb", JsonValue::Type::Number, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const size_t M = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "M", 256)));
        const size_t K = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "K", 256)));
        const size_t N = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "N", 256)));
        const std::string precision = json_get_string(jbody, "precision", "f32");
        const std::string backend = json_get_string(jbody, "backend", "auto_asm");
        const int threads = static_cast<int>(json_get_number(jbody, "threads", 2));
        const size_t budget_kb = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "budget_kb", 65536)));

        XK_ExecutionPlan p;
        std::string err;
        if (!inspect_gemm_plan(M, K, N, precision, backend, threads, clamp_budget_kb_to_bytes(static_cast<double>(budget_kb)), p, err)) {
            out_status_code = 400;
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        std::ostringstream o;
        o << "{\"ok\":true,"
          << "\"kernel\":\"" << json_escape(kernel_kind_to_string(p.kernel)) << "\","
          << "\"axis\":\"" << json_escape(parallel_axis_to_string(p.axis)) << "\","
          << "\"threads\":" << p.threads << ","
          << "\"mc\":" << p.mc << ",\"kc\":" << p.kc << ",\"nc\":" << p.nc << ","
          << "\"required_workspace_bytes\":" << p.required_workspace_bytes << ","
          << "\"arithmetic_intensity\":" << fmt_num(p.explanation.arithmetic_intensity) << ","
          << "\"is_compute_bound\":" << (p.explanation.is_compute_bound ? "true" : "false") << ","
          << "\"predicted_time_us\":" << fmt_num(p.explanation.predicted_time_us) << ","
          << "\"predicted_1t_time_us\":" << fmt_num(p.explanation.predicted_1t_time_us) << ","
          << "\"predicted_omp_overhead_us\":" << fmt_num(p.explanation.predicted_omp_overhead_us) << ","
          << "\"smt_l2_shared\":" << (p.explanation.smt_l2_shared ? "true" : "false") << ","
          << "\"budget_clamped\":" << (p.explanation.budget_clamped ? "true" : "false") << ","
          << "\"reason\":\"" << json_escape(p.explanation.reason) << "\""
          << "}";
        return o.str();
    }

    if (method == "POST" && path == "/api/benchmark/start") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"M", JsonValue::Type::Number, true},
                                    {"K", JsonValue::Type::Number, true},
                                    {"N", JsonValue::Type::Number, true},
                                    {"precision", JsonValue::Type::String, false},
                                    {"backends", JsonValue::Type::Array, false},
                                    {"threads", JsonValue::Type::Number, false},
                                    {"thread_counts", JsonValue::Type::Array, false},
                                    {"runs", JsonValue::Type::Number, false},
                                    {"cold_cache", JsonValue::Type::Bool, false},
                                    {"measurement_mode", JsonValue::Type::Bool, false},
                                    {"run_validation", JsonValue::Type::Bool, false},
                                    {"budget_kb", JsonValue::Type::Number, false},
                                    {"seed", JsonValue::Type::Number, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        BenchmarkConfig cfg;
        cfg.M = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "M", 256)));
        cfg.K = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "K", 256)));
        cfg.N = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "N", 256)));
        cfg.precision = json_get_string(jbody, "precision", "f32");
        auto bks = json_get_string_array(jbody, "backends");
        if (!bks.empty()) cfg.backends = bks;
        cfg.threads = static_cast<int>(json_get_number(jbody, "threads", 2));
        auto tcs = json_get_number_array(jbody, "thread_counts");
        for (double t : tcs) {
            if (t >= 1.0) cfg.thread_counts.push_back(static_cast<int>(t));
        }
        cfg.runs = static_cast<int>(json_get_number(jbody, "runs", 5));
        cfg.cold_cache = json_get_bool(jbody, "cold_cache", false);
        cfg.measurement_mode = json_get_bool(jbody, "measurement_mode", true);
        cfg.run_validation = json_get_bool(jbody, "run_validation", true);
        cfg.memory_budget_bytes = clamp_budget_kb_to_bytes(json_get_number(jbody, "budget_kb", 65536));
        cfg.seed = static_cast<uint32_t>(std::max(0.0, json_get_number(jbody, "seed", 42)));

        std::string err;
        if (!engine_.start_benchmark(cfg, err)) {
            out_status_code = 409;
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        return "{\"ok\":true}";
    }

    if (method == "POST" && path == "/api/benchmark/cancel") {
        engine_.cancel_benchmark();
        return "{\"ok\":true}";
    }

    if (method == "POST" && path == "/api/benchmark/clear") {
        engine_.clear_history();
        return "{\"ok\":true}";
    }

    if (method == "GET" && path == "/api/results/files") {
        std::vector<std::string> files;
        std::error_code ec;
        const std::filesystem::path results_root =
            std::filesystem::weakly_canonical(std::filesystem::path(results_dir_), ec);
        if (!ec && std::filesystem::is_directory(results_root, ec)) {
            std::filesystem::directory_iterator it(results_root, ec);
            const std::filesystem::directory_iterator end;
            while (!ec && it != end) {
                std::error_code entry_ec;
                const bool is_file = it->is_regular_file(entry_ec);
                if (!entry_ec && is_file && it->path().extension() == ".csv") {
                    files.push_back(it->path().filename().string());
                }
                it.increment(ec);
            }
        }
        std::sort(files.begin(), files.end());
        std::ostringstream o;
        o << "{\"ok\":true,\"files\":[";
        for (size_t i = 0; i < files.size(); ++i) {
            if (i) o << ",";
            o << "\"" << json_escape(files[i]) << "\"";
        }
        o << "]}";
        return o.str();
    }

    if (method == "POST" && path == "/api/benchmark/import_csv") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"file", JsonValue::Type::String, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const std::string file = json_get_string(jbody, "file", "v2_opt_auto_asm.csv");
        std::string resolved;
        std::string path_error;
        if (!resolve_results_csv_path(results_dir_, file, resolved, path_error)) {
            out_status_code = 400;
            return "{\"ok\":false,\"error\":\"" + json_escape(path_error) + "\"}";
        }
        const size_t n = engine_.import_csv_results(
            resolved, "CSV:" + std::filesystem::path(resolved).filename().string());
        return "{\"ok\":true,\"imported\":" + std::to_string(n) + "}";
    }

    if (method == "POST" && path == "/api/matrix_lab/run") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"M", JsonValue::Type::Number, true},
                                    {"K", JsonValue::Type::Number, true},
                                    {"N", JsonValue::Type::Number, true},
                                    {"operation", JsonValue::Type::String, false},
                                    {"precision", JsonValue::Type::String, false},
                                    {"backend", JsonValue::Type::String, false},
                                    {"threads", JsonValue::Type::Number, false},
                                    {"budget_kb", JsonValue::Type::Number, false},
                                    {"seed", JsonValue::Type::Number, false},
                                    {"validate", JsonValue::Type::Bool, false},
                                    {"custom_A", JsonValue::Type::Array, false},
                                    {"custom_B", JsonValue::Type::Array, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const std::string op = json_get_string(jbody, "operation", "gemm");
        const std::string prec = json_get_string(jbody, "precision", "f32");
        const std::string bk = json_get_string(jbody, "backend", "auto_asm");
        const size_t M = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "M", 4)));
        const size_t K = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "K", 4)));
        const size_t N = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "N", 4)));
        const int threads = static_cast<int>(json_get_number(jbody, "threads", 2));
        const size_t budget_kb = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "budget_kb", 65536)));
        const uint32_t seed = static_cast<uint32_t>(std::max(0.0, json_get_number(jbody, "seed", 42)));
        const bool validate = json_get_bool(jbody, "validate", true);
        auto cA = json_get_number_array(jbody, "custom_A");
        auto cB = json_get_number_array(jbody, "custom_B");

        MatrixRunSummary r = engine_.run_matrix_lab(
            op, prec, bk, M, K, N, threads, clamp_budget_kb_to_bytes(static_cast<double>(budget_kb)), seed, validate,
            cA.empty() ? nullptr : &cA, cB.empty() ? nullptr : &cB);
        if (!r.success) {
            out_status_code = 400;
            return "{\"ok\":false,\"error\":\"" + json_escape(r.error_message) + "\"}";
        }
        auto arr_json = [](const std::vector<double>& v) {
            std::ostringstream s;
            s << "[";
            for (size_t i = 0; i < v.size(); ++i) {
                if (i) s << ",";
                s << fmt_num(v[i]);
            }
            s << "]";
            return s.str();
        };
        std::ostringstream o;
        o << "{\"ok\":true,"
          << "\"operation\":\"" << json_escape(r.operation) << "\","
          << "\"precision\":\"" << json_escape(r.precision) << "\","
          << "\"backend\":\"" << json_escape(r.backend) << "\","
          << "\"M\":" << r.M << ",\"K\":" << r.K << ",\"N\":" << r.N << ","
          << "\"threads_used\":" << r.threads_used << ","
          << "\"elapsed_ms\":" << fmt_num(r.elapsed_ms) << ","
          << "\"gflops\":" << fmt_num(r.gflops) << ","
          << "\"effective_bandwidth_gbs\":" << fmt_num(r.effective_bandwidth_gbs) << ","
          << "\"workspace_bytes\":" << r.workspace_bytes << ","
          << "\"working_set_bytes\":" << r.working_set_bytes << ","
          << "\"aligned_64b\":" << (r.aligned_64b ? "true" : "false") << ","
          << "\"has_plan\":" << (r.has_plan ? "true" : "false") << ","
          << "\"plan_kernel\":\"" << json_escape(r.has_plan ? kernel_kind_to_string(r.plan.kernel) : r.backend) << "\","
          << "\"plan_reason\":\"" << json_escape(r.has_plan ? r.plan.explanation.reason : "") << "\","
          << "\"mc\":" << (r.has_plan ? r.plan.mc : 0) << ","
          << "\"kc\":" << (r.has_plan ? r.plan.kc : 0) << ","
          << "\"nc\":" << (r.has_plan ? r.plan.nc : 0) << ","
          << "\"a_rows\":" << r.a_preview_rows << ",\"a_cols\":" << r.a_preview_cols << ",\"a_preview\":" << arr_json(r.a_preview) << ","
          << "\"b_rows\":" << r.b_preview_rows << ",\"b_cols\":" << r.b_preview_cols << ",\"b_preview\":" << arr_json(r.b_preview) << ","
          << "\"c_rows\":" << r.c_preview_rows << ",\"c_cols\":" << r.c_preview_cols << ",\"c_preview\":" << arr_json(r.c_preview) << ","
          << "\"validation\":" << serialize_validation(r.validation)
          << "}";
        return o.str();
    }

    if (method == "GET" && path == "/api/logs") {
        const auto logs = engine_.get_logs();
        std::ostringstream oss;
        oss << "{\"logs\":[";
        for (size_t i = 0; i < logs.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "{\"timestamp\":\"" << json_escape(logs[i].timestamp)
                << "\",\"level\":\"" << json_escape(logs[i].level)
                << "\",\"message\":\"" << json_escape(logs[i].message) << "\"}";
        }
        oss << "]}";
        return oss.str();
    }

    if (method == "POST" && path == "/api/logs/clear") {
        engine_.clear_logs();
        return "{\"ok\":true}";
    }

    if (method == "POST" && path == "/api/matrix_lab/blas") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"M", JsonValue::Type::Number, true},
                                    {"N", JsonValue::Type::Number, true},
                                    {"K", JsonValue::Type::Number, true},
                                    {"precision", JsonValue::Type::String, false},
                                    {"layout", JsonValue::Type::String, false},
                                    {"trans_a", JsonValue::Type::String, false},
                                    {"trans_b", JsonValue::Type::String, false},
                                    {"alpha", JsonValue::Type::Number, false},
                                    {"beta", JsonValue::Type::Number, false},
                                    {"threads", JsonValue::Type::Number, false},
                                    {"budget_mb", JsonValue::Type::Number, false},
                                    {"seed", JsonValue::Type::Number, false},
                                    {"validate", JsonValue::Type::Bool, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const std::string precision = json_get_string(jbody, "precision", "f32");
        const std::string layout = json_get_string(jbody, "layout", "row");
        const std::string trans_a = json_get_string(jbody, "trans_a", "N");
        const std::string trans_b = json_get_string(jbody, "trans_b", "N");
        const size_t M = static_cast<size_t>(std::max(1.0, json_get_number(jbody, "M", 64)));
        const size_t N = static_cast<size_t>(std::max(1.0, json_get_number(jbody, "N", 64)));
        const size_t K = static_cast<size_t>(std::max(1.0, json_get_number(jbody, "K", 64)));
        const double alpha = json_get_number(jbody, "alpha", 1.0);
        const double beta = json_get_number(jbody, "beta", 0.0);
        const int threads = static_cast<int>(json_get_number(jbody, "threads", 0));
        const size_t budget_mb = static_cast<size_t>(std::max(0.0, json_get_number(jbody, "budget_mb", 64)));
        const uint32_t seed = static_cast<uint32_t>(std::max(1.0, json_get_number(jbody, "seed", 42)));
        const bool validate = json_get_bool(jbody, "validate", true);

        bool busy_conflict = false;
        const MatrixRunSummary r = engine_.run_generalized_blas_lab(
            precision, layout, trans_a, trans_b, M, N, K, alpha, beta,
            threads, clamp_budget_mb_to_bytes(static_cast<double>(budget_mb)), seed, validate, busy_conflict);
        if (busy_conflict) {
            out_status_code = 409;
            return "{\"ok\":false,\"success\":false,\"error\":\"" + json_escape(r.error_message) + "\"}";
        }

        std::ostringstream oss;
        oss << "{\"ok\":" << (r.success ? "true" : "false")
            << ",\"success\":" << (r.success ? "true" : "false")
            << ",\"error\":\"" << json_escape(r.error_message) << "\""
            << ",\"precision\":\"" << json_escape(r.precision) << "\""
            << ",\"backend\":\"" << json_escape(r.backend) << "\""
            << ",\"M\":" << r.M << ",\"K\":" << r.K << ",\"N\":" << r.N
            << ",\"threads_used\":" << r.threads_used
            << ",\"elapsed_ms\":" << fmt_num(r.elapsed_ms)
            << ",\"gflops\":" << fmt_num(r.gflops)
            << ",\"workspace_bytes\":" << r.workspace_bytes
            << ",\"kernel\":\"" << json_escape(kernel_kind_to_string(r.plan.kernel)) << "\""
            << ",\"validation\":{\"executed\":" << (r.validation.executed ? "true" : "false")
            << ",\"passed\":" << (r.validation.passed ? "true" : "false")
            << ",\"max_abs_error\":" << fmt_num(r.validation.max_abs_error)
            << ",\"max_rel_error\":" << fmt_num(r.validation.max_rel_error)
            << ",\"rmse\":" << fmt_num(r.validation.rmse) << "}}";
        return oss.str();
    }

    if (method == "POST" && path == "/api/reliability/run") {
        std::string jerr;
        if (!validate_json_payload(jbody,
                                   {{"precision", JsonValue::Type::String, false},
                                    {"backend", JsonValue::Type::String, false},
                                    {"seed", JsonValue::Type::Number, false}},
                                   jerr)) {
            out_status_code = 400;
            return json_error_response(jerr);
        }
        const std::string prec = json_get_string(jbody, "precision", "f32");
        const std::string bk = json_get_string(jbody, "backend", "auto_asm");
        const uint32_t seed = static_cast<uint32_t>(std::max(0.0, json_get_number(jbody, "seed", 42)));
        std::string err;
        auto results = engine_.run_reliability_suite(prec, bk, seed, err);
        if (!err.empty()) {
            out_status_code = 409;
            return "{\"ok\":false,\"error\":\"" + json_escape(err) + "\"}";
        }
        std::ostringstream o;
        o << "{\"ok\":true,\"cases\":[";
        for (size_t i = 0; i < results.size(); ++i) {
            if (i) o << ",";
            o << serialize_validation(results[i]);
        }
        o << "]}";
        return o.str();
    }

    if (method == "GET" && path == "/api/report/markdown") {
        const DiagnosticsReport diag = collect_diagnostics_report();
        const auto history = engine_.get_history();
        const auto insights = generate_engineering_insights(diag, history);
        out_content_type = "text/markdown; charset=utf-8";
        return export_report_markdown(diag, history, insights);
    }

    if (method == "GET" && path == "/api/report/csv") {
        const auto history = engine_.get_history();
        out_content_type = "text/csv; charset=utf-8";
        return export_report_csv(history);
    }

    out_status_code = 404;
    return "{\"ok\":false,\"error\":\"Not found\"}";
}

bool WorkbenchHttpServer::start(uint16_t port, std::string& out_error,
                                const std::function<void(uint16_t)>& on_ready) {
#if defined(_WIN32)
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        out_error = "WSAStartup failed";
        return false;
    }
#endif
    intptr_t sock = static_cast<intptr_t>(socket(AF_INET, SOCK_STREAM, 0));
    if (sock < 0) {
#if defined(_WIN32)
        WSACleanup();
#endif
        out_error = "socket() failed";
        return false;
    }

    int opt = 1;
    setsockopt(NATIVE_SOCK(sock), SOL_SOCKET, SO_REUSEADDR,
               reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // Strictly 127.0.0.1
    addr.sin_port = htons(port);

    if (bind(NATIVE_SOCK(sock), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        CLOSE_SOCK(sock);
#if defined(_WIN32)
        WSACleanup();
#endif
        out_error = "bind() failed on 127.0.0.1:" + std::to_string(port);
        return false;
    }

    socklen_t len = sizeof(addr);
    if (getsockname(NATIVE_SOCK(sock), reinterpret_cast<sockaddr*>(&addr), &len) == 0) {
        port_ = ntohs(addr.sin_port);
    } else {
        port_ = port;
    }

    if (listen(NATIVE_SOCK(sock), 16) < 0) {
        CLOSE_SOCK(sock);
#if defined(_WIN32)
        WSACleanup();
#endif
        out_error = "listen() failed";
        return false;
    }

    listen_sock_ = sock;
    running_.store(true);

    {
        std::lock_guard<std::mutex> lk(queue_mutex_);
        workers_stopping_ = false;
    }
    constexpr size_t kNumWorkers = 8;
    workers_.reserve(kNumWorkers);
    for (size_t i = 0; i < kNumWorkers; ++i) {
        workers_.emplace_back(&WorkbenchHttpServer::client_worker_loop, this);
    }
    if (on_ready) {
        on_ready(port_);
    }

    while (running_.load(std::memory_order_relaxed)) {
#if defined(_WIN32)
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(NATIVE_SOCK(listen_sock_), &rfds);
        timeval tv{};
        tv.tv_sec = 0;
        tv.tv_usec = 150000;
        int ready = select(0, &rfds, nullptr, nullptr, &tv);
#else
        pollfd pfd{};
        pfd.fd = NATIVE_SOCK(listen_sock_);
        pfd.events = POLLIN;
        int ready = poll(&pfd, 1, 150);
#endif
        if (ready <= 0) continue;
        if (!running_.load(std::memory_order_relaxed)) break;

        sockaddr_in cli{};
        socklen_t clen = sizeof(cli);
        intptr_t cs = static_cast<intptr_t>(
            accept(NATIVE_SOCK(listen_sock_), reinterpret_cast<sockaddr*>(&cli), &clen));
        if (cs < 0) {
            if (!running_.load(std::memory_order_relaxed)) break;
            continue;
        }

        // Apply 5s recv/send timeouts to protect against Slowloris / hung sockets (HIGH-04)
#if defined(_WIN32)
        DWORD timeout_ms = 5000;
        setsockopt(NATIVE_SOCK(cs), SOL_SOCKET, SO_RCVTIMEO,
                   reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));
        setsockopt(NATIVE_SOCK(cs), SOL_SOCKET, SO_SNDTIMEO,
                   reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));
#else
        timeval sock_tv{};
        sock_tv.tv_sec = 5;
        sock_tv.tv_usec = 0;
        setsockopt(NATIVE_SOCK(cs), SOL_SOCKET, SO_RCVTIMEO, &sock_tv, sizeof(sock_tv));
        setsockopt(NATIVE_SOCK(cs), SOL_SOCKET, SO_SNDTIMEO, &sock_tv, sizeof(sock_tv));
#endif

        {
            std::lock_guard<std::mutex> lk(queue_mutex_);
            if (client_queue_.size() >= 64) {
                CLOSE_SOCK(cs);
                continue;
            }
            client_queue_.push(cs);
        }
        queue_cv_.notify_one();
    }

    stop();
    return true;
}

void WorkbenchHttpServer::client_worker_loop() {
    while (true) {
        intptr_t cs = -1;
        {
            std::unique_lock<std::mutex> lk(queue_mutex_);
            queue_cv_.wait(lk, [&]() { return workers_stopping_ || !client_queue_.empty(); });
            if (workers_stopping_ && client_queue_.empty()) break;
            cs = client_queue_.front();
            client_queue_.pop();
        }
        if (cs >= 0) {
            try {
                serve_client(cs);
            } catch (const std::exception& e) {
                std::cerr << "[nvxk_workbench] worker recovered from exception: "
                          << e.what() << "\n";
            } catch (...) {
                std::cerr << "[nvxk_workbench] worker recovered from unknown exception\n";
            }
        }
    }
}

void WorkbenchHttpServer::stop_workers() {
    {
        std::lock_guard<std::mutex> lk(queue_mutex_);
        workers_stopping_ = true;
        while (!client_queue_.empty()) {
            CLOSE_SOCK(client_queue_.front());
            client_queue_.pop();
        }
    }
    queue_cv_.notify_all();
    for (auto& w : workers_) {
        if (w.joinable()) w.join();
    }
    workers_.clear();
}

void WorkbenchHttpServer::stop() {
    running_.store(false, std::memory_order_relaxed);
    if (listen_sock_ >= 0) {
        const intptr_t s_to_close = listen_sock_;
        listen_sock_ = -1;
#if !defined(_WIN32)
        shutdown(NATIVE_SOCK(s_to_close), SHUT_RDWR);
#endif
        CLOSE_SOCK(s_to_close);
        stop_workers();
#if defined(_WIN32)
        WSACleanup();
#endif
    } else {
        stop_workers();
    }
}

void WorkbenchHttpServer::serve_client(intptr_t client_sock) {
    ClientSocketGuard socket_guard{client_sock};
    std::string req;
    char buf[4096];
    size_t content_length = 0;
    size_t header_end = std::string::npos;
    bool payload_too_large = false;
    bool invalid_content_length = false;

    constexpr size_t kMaxReqBytes = 2 * 1024 * 1024;
    while (req.size() < kMaxReqBytes + 8192) {
        const auto n = recv(NATIVE_SOCK(client_sock), buf, sizeof(buf), 0);
        if (n <= 0) break;
        req.append(buf, static_cast<size_t>(n));
        if (header_end == std::string::npos) {
            header_end = req.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                std::string hdrs = req.substr(0, header_end);
                std::string lower = hdrs;
                std::transform(lower.begin(), lower.end(), lower.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                size_t cl = lower.find("content-length:");
                if (cl != std::string::npos) {
                    const char* p = lower.c_str() + cl + 15;
                    while (*p == ' ' || *p == '\t') ++p;
                    if (*p == '-') {
                        invalid_content_length = true;
                        break;
                    }
                    char* endp = nullptr;
                    errno = 0;
                    const unsigned long long parsed = std::strtoull(p, &endp, 10);
                    if (endp == p) {
                        invalid_content_length = true;
                        break;
                    }
                    if (errno == ERANGE || parsed > kMaxReqBytes) {
                        payload_too_large = true;
                        break;
                    }
                    content_length = static_cast<size_t>(parsed);
                }
            }
        }
        if (header_end != std::string::npos &&
            req.size() - (header_end + 4) >= content_length) {
            break;
        }
    }

    if (header_end == std::string::npos) {
        return;
    }

    int status_code = 200;
    std::string content_type = "application/json";
    std::string resp_body;

    if (payload_too_large) {
        status_code = 413;
        resp_body = "{\"ok\":false,\"error\":\"Payload Too Large (max 2 MiB)\"}";
    } else if (invalid_content_length) {
        status_code = 400;
        resp_body = "{\"ok\":false,\"error\":\"Invalid Content-Length header\"}";
    } else if (req.size() - (header_end + 4) < content_length) {
        status_code = 400;
        resp_body = "{\"ok\":false,\"error\":\"Incomplete request body\"}";
    } else {
        const size_t line_end = req.find("\r\n");
        std::istringstream rl(req.substr(0, line_end));
        std::string method, full_path;
        rl >> method >> full_path;
        std::string path = full_path;
        const size_t qpos = path.find('?');
        if (qpos != std::string::npos) path = path.substr(0, qpos);
        std::string lower_hdrs = req.substr(0, header_end);
        std::transform(lower_hdrs.begin(), lower_hdrs.end(), lower_hdrs.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        const std::string host_hdr = extract_header_value(lower_hdrs, "host:");
        const std::string origin_hdr = extract_header_value(lower_hdrs, "origin:");
        if (!is_allowed_local_host(host_hdr) ||
            (method == "POST" && !is_allowed_local_origin(origin_hdr, port_))) {
            status_code = 403;
            resp_body = "{\"ok\":false,\"error\":\"Forbidden Host or Origin (localhost only)\"}";
        } else {
            const std::string body = req.substr(header_end + 4, content_length);
            try {
                resp_body = handle_api_request(method, path, body, status_code, content_type);
            } catch (const std::exception& e) {
                status_code = 500;
                content_type = "application/json; charset=utf-8";
                resp_body = "{\"ok\":false,\"error\":\"Internal server error: " +
                            json_escape(e.what()) + "\"}";
            } catch (...) {
                status_code = 500;
                content_type = "application/json; charset=utf-8";
                resp_body = "{\"ok\":false,\"error\":\"Internal server error\"}";
            }
        }
    }

    const char* status_text = (status_code == 200) ? "OK"
                              : (status_code == 400) ? "Bad Request"
                              : (status_code == 403) ? "Forbidden"
                              : (status_code == 404) ? "Not Found"
                              : (status_code == 405) ? "Method Not Allowed"
                              : (status_code == 409) ? "Conflict"
                              : (status_code == 413) ? "Payload Too Large"
                              : (status_code == 500) ? "Internal Server Error"
                                                     : "Error";

    std::ostringstream resp;
    resp << "HTTP/1.1 " << status_code << " " << status_text << "\r\n"
         << "Content-Type: " << content_type << "\r\n"
         << "Content-Length: " << resp_body.size() << "\r\n"
         << "Cache-Control: no-store\r\n"
         << "X-Content-Type-Options: nosniff\r\n"
         << "Referrer-Policy: no-referrer\r\n"
         << "Connection: close\r\n\r\n"
         << resp_body;
    const std::string wire = resp.str();

    size_t sent = 0;
    while (sent < wire.size()) {
#if defined(__linux__)
        constexpr int kSendFlags = MSG_NOSIGNAL;
#else
        constexpr int kSendFlags = 0;
#endif
        const auto n = send(NATIVE_SOCK(client_sock), wire.data() + sent,
                            static_cast<int>(wire.size() - sent), kSendFlags);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

}  // namespace nvxk_wb