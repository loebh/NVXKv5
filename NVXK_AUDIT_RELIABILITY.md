This file is a merged representation of a subset of the codebase, containing specifically included files and files not matching ignore patterns, combined into a single document by Repomix.

# File Summary

## Purpose
This file contains a packed representation of a subset of the repository's contents that is considered the most important context.
It is designed to be easily consumable by AI systems for analysis, code review,
or other automated processes.

## File Format
The content is organized as follows:
1. This summary section
2. Repository information
3. Directory structure
4. Repository files (if enabled)
5. Multiple file entries, each consisting of:
  a. A header with the file path (## File: path/to/file)
  b. The full contents of the file in a code block

## Usage Guidelines
- This file should be treated as read-only. Any changes should be made to the
  original repository files, not this packed version.
- When processing this file, use the file path to distinguish
  between different files in the repository.
- Be aware that this file may contain sensitive information. Handle it with
  the same level of security as you would the original repository.

## Notes
- Some files may have been excluded based on .gitignore rules and Repomix's configuration
- Binary files are not included in this packed representation. Please refer to the Repository Structure section for a complete list of file paths, including binary files
- Only files matching these patterns are included: src/**, include/**, tests/**, cmake/**, CMakeLists.txt, makefile, README.md, CHANGELOG, NVXK_ENGINEERING_CHANGELOG, CONTRIBUTING.md
- Files matching these patterns are excluded: **/third_party/**, **/build/**, **/.git/**, **/.build_obj/**, **/ui/**, **/*.exe, **/*.dll, **/*.obj, **/*.lib
- Files matching patterns in .gitignore are excluded
- Files matching default ignore patterns are excluded
- Files are sorted by Git change count (files with more changes are at the bottom)

# Directory Structure
````
cmake/
  FindBLIS.cmake
  FindHWLOC.cmake
include/
  nvxk/
    blas_backend.hpp
    config.hpp
    dispatcher.hpp
    simd.hpp
    topology.hpp
    unified.hpp
  nvxk_c.h
  nvxk.h
src/
  backends/
    blis/
      nvxk_blis_backend.cpp
    highway/
      nvxk_highway_backend.cpp
      nvxk_highway_kernels-inl.h
  cli/
    nvxk_cli.cpp
  core/
    nvxk_config.cpp
    nvxk_dispatcher.cpp
  topology/
    nvxk_topology.cpp
  nvxk_api.cpp
  nvxk_hw.cpp
  nvxk_internal.h
  nvxk_kernels_avx2.cpp
  nvxk_kernels_scalar.cpp
  nvxk_planner.cpp
  nvxk_workspace.cpp
tests/
  nvxk_test.cpp
  unified_integration_test.cpp
  workbench_test.cpp
CMakeLists.txt
CONTRIBUTING.md
makefile
README.md
````

# Files

## File: src/nvxk_kernels_scalar.cpp
````cpp
#include "nvxk_internal.h"
#include <algorithm>
#include <cstddef>
#include <limits>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace xk_internal {

void scalar_gemm_f32(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(
            std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                const size_t i = static_cast<size_t>(i_s);
                float* c_row = &C[i * N];
                for (size_t j = 0; j < N; ++j) c_row[j] = 0.0f;
                for (size_t k = 0; k < K; ++k) {
                    const float a_ik = A[i * K + k];
                    const float* b_row = &B[k * N];
                    for (size_t j = 0; j < N; ++j) {
                        c_row[j] += a_ik * b_row[j];
                    }
                }
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    XK_gemm_ikj(A, B, C, M, K, N);
}

void scalar_gemm_f64(const double* A, const double* B, double* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(
            std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                const size_t i = static_cast<size_t>(i_s);
                double* c_row = &C[i * N];
                for (size_t j = 0; j < N; ++j) c_row[j] = 0.0;
                for (size_t k = 0; k < K; ++k) {
                    const double a_ik = A[i * K + k];
                    const double* b_row = &B[k * N];
                    for (size_t j = 0; j < N; ++j) {
                        c_row[j] += a_ik * b_row[j];
                    }
                }
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    XK_gemm_ikj(A, B, C, M, K, N);
}

namespace {

template <typename T>
void scalar_gemm_blas_row_impl(XK_Transpose trans_a, XK_Transpose trans_b,
                               size_t M, size_t N, size_t K,
                               T alpha, const T* A, size_t lda,
                               const T* B, size_t ldb,
                               T beta, T* C, size_t ldc,
                               int threads, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    const bool ta = (trans_a == XK_Transpose::Trans);
    const bool tb = (trans_b == XK_Transpose::Trans);
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);

    auto run_row = [&](size_t i) {
        T* c_row = C + i * ldc;
        // NaN-safe beta scaling: never read C when beta == 0
        if (beta == zero) {
            for (size_t j = 0; j < N; ++j) c_row[j] = zero;
        } else if (beta != one) {
            for (size_t j = 0; j < N; ++j) c_row[j] *= beta;
        }
        if (K == 0 || alpha == zero) return;

        if (!tb) {
            // B is RowMajor (K x N): IKJ loop order for contiguous B access
            for (size_t k = 0; k < K; ++k) {
                const T a_val = alpha * (ta ? A[k * lda + i] : A[i * lda + k]);
                const T* b_row = B + k * ldb;
                for (size_t j = 0; j < N; ++j) {
                    c_row[j] += a_val * b_row[j];
                }
            }
        } else {
            // B is Transposed (stored as N x K): dot product along contiguous K
            for (size_t j = 0; j < N; ++j) {
                const T* b_col = B + j * ldb;
                T sum = zero;
                if (!ta) {
                    const T* a_row = A + i * lda;
                    for (size_t k = 0; k < K; ++k) {
                        sum += a_row[k] * b_col[k];
                    }
                } else {
                    for (size_t k = 0; k < K; ++k) {
                        sum += A[k * lda + i] * b_col[k];
                    }
                }
                c_row[j] += alpha * sum;
            }
        }
    };

#if defined(_OPENMP)
    if (threads > 1 && M >= 2 &&
        M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max())) {
        const int tc = static_cast<int>(std::min(static_cast<size_t>(threads), M));
        const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
        #pragma omp parallel num_threads(tc)
        {
            #pragma omp single nowait
            if (actual_thread_count != nullptr) {
                *actual_thread_count = omp_get_num_threads();
            }
            #pragma omp for schedule(static)
            for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
                run_row(static_cast<size_t>(i_s));
            }
        }
        return;
    }
#else
    (void)threads;
#endif
    for (size_t i = 0; i < M; ++i) {
        run_row(i);
    }
}

}  // namespace

void scalar_gemm_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          int threads, int* actual_thread_count) {
    scalar_gemm_blas_row_impl<float>(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb,
                                     beta, C, ldc, threads, actual_thread_count);
}

void scalar_gemm_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          int threads, int* actual_thread_count) {
    scalar_gemm_blas_row_impl<double>(trans_a, trans_b, M, N, K,
                                      alpha, A, lda, B, ldb,
                                      beta, C, ldc, threads, actual_thread_count);
}

void scalar_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                         size_t M, size_t K, size_t N) {
    const size_t c_count = xk_detail::checked_element_count(M, N);
    for (size_t i = 0; i < c_count; ++i) C[i] = 0;
    for (size_t i = 0; i < M; ++i) {
        int64_t* c_row = &C[i * N];
        for (size_t k = 0; k < K; ++k) {
            const int64_t a_ik = static_cast<int64_t>(A[i * K + k]);
            const int32_t* b_row = &B[k * N];
            for (size_t j = 0; j < N; ++j) {
                const int64_t prod = a_ik * static_cast<int64_t>(b_row[j]);
                c_row[j] = xk_detail::add_checked(c_row[j], prod);
            }
        }
    }
}

}  // namespace xk_internal
````

## File: src/nvxk_workspace.cpp
````cpp
#include <nvxk.h>
#include <cstdlib>
#include <limits>
#include <new>
#include <stdexcept>
#if defined(_WIN32)
#include <malloc.h>
#endif

namespace {

void* xk_aligned_alloc(size_t bytes) {
    if (bytes == 0) return nullptr;
#if defined(_WIN32)
    void* ptr = _aligned_malloc(bytes, 64);
    if (!ptr) throw std::bad_alloc();
    return ptr;
#else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, 64, bytes) != 0 || !ptr) {
        throw std::bad_alloc();
    }
    return ptr;
#endif
}

void xk_aligned_free(void* ptr) noexcept {
    if (!ptr) return;
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    free(ptr);
#endif
}

}  // namespace

XK_Workspace::XK_Workspace(size_t memory_budget_bytes)
    : budget_bytes_(memory_budget_bytes),
      b_ptr_(nullptr),
      b_bytes_(0),
      a_ptr_(nullptr),
      a_bytes_(0),
      a_slot_stride_(0) {}

XK_Workspace::~XK_Workspace() {
    release();
}

void XK_Workspace::set_memory_budget(size_t bytes) {
    budget_bytes_ = bytes;
    if (budget_bytes_ > 0 && allocated_bytes() > budget_bytes_) {
        release();
    }
}

void XK_Workspace::prepare_raw(size_t elem_size, size_t b_elems,
                               size_t a_elems_per_thread, int num_threads) {
    if (num_threads < 1) num_threads = 1;

    // Pad each thread's A_packed slot to a 64-byte cache-line boundary to prevent false sharing.
    const size_t align_elems = (elem_size >= 64) ? 1 : (64 / elem_size);
    const size_t slot_stride = xk_detail::checked_round_up(a_elems_per_thread, align_elems);
    const size_t total_a_elems =
        xk_detail::checked_element_count(slot_stride, static_cast<size_t>(num_threads));

    const size_t need_b_bytes =
        xk_detail::checked_element_count(b_elems, elem_size);
    const size_t need_a_bytes =
        xk_detail::checked_element_count(total_a_elems, elem_size);

    if (need_b_bytes > std::numeric_limits<size_t>::max() - need_a_bytes) {
        throw std::length_error("XK_Workspace: requested size overflows size_t");
    }
    const size_t total_need = need_b_bytes + need_a_bytes;
    if (budget_bytes_ > 0 && total_need > budget_bytes_) {
        throw std::length_error("XK_Workspace: required scratchpad exceeds memory budget");
    }

    const size_t retained_b = (need_b_bytes > b_bytes_) ? need_b_bytes : b_bytes_;
    const size_t retained_a = (need_a_bytes > a_bytes_) ? need_a_bytes : a_bytes_;
    const bool watermark_exceeds_budget =
        (budget_bytes_ > 0) &&
        (retained_b > budget_bytes_ || retained_a > budget_bytes_ - retained_b);

    if (watermark_exceeds_budget) {
        // Reallocate to exact needed sizes so retained watermark never exceeds budget_bytes_.
        void* next_b = xk_aligned_alloc(need_b_bytes);
        void* next_a = nullptr;
        try {
            next_a = xk_aligned_alloc(need_a_bytes);
        } catch (...) {
            xk_aligned_free(next_b);
            throw;
        }
        xk_aligned_free(b_ptr_);
        xk_aligned_free(a_ptr_);
        b_ptr_ = next_b;
        b_bytes_ = need_b_bytes;
        a_ptr_ = next_a;
        a_bytes_ = need_a_bytes;
    } else {
        if (need_b_bytes > b_bytes_) {
            void* next_b = xk_aligned_alloc(need_b_bytes);
            xk_aligned_free(b_ptr_);
            b_ptr_ = next_b;
            b_bytes_ = need_b_bytes;
        }

        if (need_a_bytes > a_bytes_) {
            void* next_a = xk_aligned_alloc(need_a_bytes);
            xk_aligned_free(a_ptr_);
            a_ptr_ = next_a;
            a_bytes_ = need_a_bytes;
        }
    }

    a_slot_stride_ = slot_stride;
}

void XK_Workspace::prepare_f32(size_t b_floats, size_t a_floats_per_thread,
                               int num_threads) {
    prepare_raw(sizeof(float), b_floats, a_floats_per_thread, num_threads);
}

void XK_Workspace::prepare_f64(size_t b_doubles, size_t a_doubles_per_thread,
                               int num_threads) {
    prepare_raw(sizeof(double), b_doubles, a_doubles_per_thread, num_threads);
}

void XK_Workspace::release() noexcept {
    xk_aligned_free(b_ptr_);
    xk_aligned_free(a_ptr_);
    b_ptr_ = nullptr;
    b_bytes_ = 0;
    a_ptr_ = nullptr;
    a_bytes_ = 0;
    a_slot_stride_ = 0;
}
````

## File: CONTRIBUTING.md
````markdown
# Hướng dẫn Đóng góp cho NVXK (Contributing Guide)

NVXK được phát triển theo tiêu chuẩn kỹ thuật hệ thống hiệu năng cao và nghiên cứu khoa học thực nghiệm. Mọi thay đổi mã nguồn hoặc tài liệu cần tuân thủ các quy tắc dưới đây.

## 1. Nguyên tắc Kỹ thuật Bắt buộc

1. **Không phá vỡ phân phát tập lệnh động (Runtime Dispatch)**:
   * Không bao giờ thêm cờ toàn cục `-mavx2`, `-mfma`, `-march=native` vào `CXXFLAGS` trong `makefile` hoặc `CMakeLists.txt`.
   * Mọi hàm dùng intrinsics hoặc inline Assembly AVX2+FMA phải được gắn `__attribute__((target("avx2,fma")))` và nằm sau kiểm tra runtime `XK_has_avx2_fma()`.
2. **Bắt buộc duy trì nhánh Fallback Di động**:
   * Mọi kernel mới phải có nhánh fallback thuần C++11 tương đương và vượt qua `make test-scalar`.
3. **Không đánh đổi độ chính xác và độ an toàn bộ nhớ**:
   * Mọi hàm công khai phải kiểm tra con trỏ null (`validate_ptrs`), tràn kích thước (`checked_element_count`), và chống chồng lấn bộ nhớ (`validate_no_aliasing`).
   * Không cấp phát bộ nhớ động hoặc ném ngoại lệ C++ bên trong vùng `#pragma omp parallel`.
4. **Chứng minh mọi tối ưu hóa bằng dữ liệu**:
   * Không giữ lại mã phức tạp (đặc biệt là Assembly) nếu không có số liệu benchmark có kiểm soát chứng minh cải thiện vượt độ lệch chuẩn.

## 2. Quy trình Kiểm tra Trước khi Gửi Thay đổi

Chạy đủ 4 lệnh sau và đảm bảo không có cảnh báo `-Wall -Wextra`:

```bash
make clean
make all
make test
make test-scalar
make test-san
```

Nếu thay đổi ảnh hưởng đến hiệu năng, chạy benchmark so sánh trước và sau tối thiểu 7 mẫu (`--runs 7`) ở cả chế độ mặc định và `--cold-cache`, đồng thời ghi rõ phần cứng CPU, trình biên dịch và cờ biên dịch.

## 3. Quy chuẩn Mã nguồn và Tài liệu

* Chuẩn ngôn ngữ lõi: C++11 (`-std=c++11`), không dùng tiện ích mở rộng phụ thuộc trình biên dịch ngoài các khối `#if defined(...)` đã bao bọc rõ ràng.
* Giao diện C ABI (`include/nvxk_c.h`): Phải biên dịch sạch bằng trình biên dịch C99, không để rò rỉ ngoại lệ C++ qua ranh giới `extern "C"`.
* Cập nhật tài liệu: Khi thay đổi chữ ký API, cờ CLI hoặc quy trình build, phải cập nhật đồng bộ `README.md`, `docs/API_REFERENCE.md` và `CHANGELOG.md`.
````

## File: cmake/FindBLIS.cmake
````cmake
# FindBLIS.cmake — Locates BLIS (https://github.com/flame/blis)
# Hints: NVXK_BLIS_ROOT or BLIS_ROOT environment/CMake variable.

find_path(BLIS_INCLUDE_DIR
    NAMES blis/blis.h blis.h
    HINTS ${NVXK_BLIS_ROOT} $ENV{NVXK_BLIS_ROOT} ${BLIS_ROOT} $ENV{BLIS_ROOT}
    PATH_SUFFIXES include
)

find_library(BLIS_LIBRARY
    NAMES blis blis-mt libblis
    HINTS ${NVXK_BLIS_ROOT} $ENV{NVXK_BLIS_ROOT} ${BLIS_ROOT} $ENV{BLIS_ROOT}
    PATH_SUFFIXES lib lib64
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(BLIS DEFAULT_MSG BLIS_LIBRARY BLIS_INCLUDE_DIR)

if(BLIS_FOUND AND NOT TARGET BLIS::BLIS)
    add_library(BLIS::BLIS UNKNOWN IMPORTED)
    set_target_properties(BLIS::BLIS PROPERTIES
        IMPORTED_LOCATION "${BLIS_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${BLIS_INCLUDE_DIR}"
    )
endif()
````

## File: cmake/FindHWLOC.cmake
````cmake
# FindHWLOC.cmake — Locates hwloc (https://www.open-mpi.org/projects/hwloc/)
# Hints: NVXK_HWLOC_ROOT or HWLOC_ROOT environment/CMake variable.

find_path(HWLOC_INCLUDE_DIR
    NAMES hwloc.h
    HINTS ${NVXK_HWLOC_ROOT} $ENV{NVXK_HWLOC_ROOT} ${HWLOC_ROOT} $ENV{HWLOC_ROOT}
    PATH_SUFFIXES include
)

find_library(HWLOC_LIBRARY
    NAMES hwloc libhwloc
    HINTS ${NVXK_HWLOC_ROOT} $ENV{NVXK_HWLOC_ROOT} ${HWLOC_ROOT} $ENV{HWLOC_ROOT}
    PATH_SUFFIXES lib lib64
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(HWLOC DEFAULT_MSG HWLOC_LIBRARY HWLOC_INCLUDE_DIR)

if(HWLOC_FOUND AND NOT TARGET HWLOC::HWLOC)
    add_library(HWLOC::HWLOC UNKNOWN IMPORTED)
    set_target_properties(HWLOC::HWLOC PROPERTIES
        IMPORTED_LOCATION "${HWLOC_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${HWLOC_INCLUDE_DIR}"
    )
endif()
````

## File: include/nvxk/blas_backend.hpp
````cpp
#ifndef NVXK_BLAS_BACKEND_HPP
#define NVXK_BLAS_BACKEND_HPP

#include <nvxk.h>
#include <cstddef>
#include <string>

namespace nvxk {
namespace blas {

struct BlisInfo {
    bool compiled_in = false;
    bool available = false;
    std::string version = "unavailable (compiled with NVXK_ENABLE_BLIS=OFF)";
    std::string threading = "none";
};

BlisInfo query_info();

// Zero-copy BLIS GEMM bridge: C = alpha * op(A) * op(B) + beta * C.
// Returns true if executed via BLIS, false if BLIS is not available (caller
// should fall back to NVXK native kernels).
bool blis_gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   float alpha, const float* A, size_t lda,
                   const float* B, size_t ldb,
                   float beta, float* C, size_t ldc,
                   int num_threads);

bool blis_gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   double alpha, const double* A, size_t lda,
                   const double* B, size_t ldb,
                   double beta, double* C, size_t ldc,
                   int num_threads);

// Additional BLAS Level-2/3 operations (BLIS when compiled in, NVXK native fallback otherwise)
void syrk_f32(bool upper, XK_Transpose trans, size_t N, size_t K,
              float alpha, const float* A, size_t lda,
              float beta, float* C, size_t ldc, int num_threads = 1);

void syrk_f64(bool upper, XK_Transpose trans, size_t N, size_t K,
              double alpha, const double* A, size_t lda,
              double beta, double* C, size_t ldc, int num_threads = 1);

// Solve L*X = alpha*B (lower unit/non-unit triangular, RowMajor, Left side)
void trsm_lower_left_f32(bool unit_diag, size_t M, size_t N,
                         float alpha, const float* L, size_t ldl,
                         float* B, size_t ldb, int num_threads = 1);

void trsm_lower_left_f64(bool unit_diag, size_t M, size_t N,
                         double alpha, const double* L, size_t ldl,
                         double* B, size_t ldb, int num_threads = 1);

}  // namespace blas
}  // namespace nvxk

#endif  // NVXK_BLAS_BACKEND_HPP
````

## File: include/nvxk/config.hpp
````cpp
#ifndef NVXK_CONFIG_HPP
#define NVXK_CONFIG_HPP

#include <cstddef>
#include <string>

#define NVXK_UNIFIED_VERSION_MAJOR 5
#define NVXK_UNIFIED_VERSION_MINOR 0
#define NVXK_UNIFIED_VERSION_PATCH 0
#define NVXK_UNIFIED_VERSION_STRING "5.0.0"

#if defined(NVXK_ENABLE_HIGHWAY)
#define NVXK_HAS_HIGHWAY 1
#else
#define NVXK_HAS_HIGHWAY 0
#endif

#if defined(NVXK_ENABLE_BLIS)
#define NVXK_HAS_BLIS 1
#else
#define NVXK_HAS_BLIS 0
#endif

#if defined(NVXK_ENABLE_HWLOC)
#define NVXK_HAS_HWLOC 1
#else
#define NVXK_HAS_HWLOC 0
#endif

namespace nvxk {

enum class BackendKind {
    Auto = 0,
    Scalar = 1,
    NvxkNative = 2,
    Highway = 3,
    Blis = 4
};

const char* backend_kind_name(BackendKind kind) noexcept;
BackendKind parse_backend_kind(const std::string& name) noexcept;

struct RuntimeConfig {
    BackendKind gemm_backend = BackendKind::Auto;
    BackendKind vector_backend = BackendKind::Auto;
    int max_threads = 0;  // 0 = auto (governed by NVXK planner & topology)
    size_t memory_budget_bytes = 64 * 1024 * 1024;
    bool enable_hwloc_affinity = true;
    bool enable_trace = false;
    bool blis_crossover_calibrated = false;
    // Policy thresholds (empirically tunable via calibrate_blis_crossover)
    double small_gemm_flops_threshold = 8192.0;
    double blis_gemm_flops_threshold = 2.0e7;
    size_t highway_min_elems_threshold = 16;
};

RuntimeConfig get_runtime_config();
void set_runtime_config(const RuntimeConfig& cfg);
void apply_env_overrides();

}  // namespace nvxk

#endif  // NVXK_CONFIG_HPP
````

## File: include/nvxk/dispatcher.hpp
````cpp
#ifndef NVXK_DISPATCHER_HPP
#define NVXK_DISPATCHER_HPP

#include <nvxk.h>
#include <nvxk/config.hpp>
#include <cstddef>
#include <string>

namespace nvxk {
namespace dispatch {

struct DispatchDecision {
    BackendKind selected_backend = BackendKind::Scalar;
    int threads = 1;
    bool pin_threads = false;
    bool fallback_occurred = false;
    double flops = 0.0;
    std::string reason;
    XK_ExecutionPlan native_plan;
};

// Explainable backend selection policy governed strictly by NVXK Core.
DispatchDecision select_gemm_backend(size_t M, size_t N, size_t K,
                                     size_t elem_bytes,
                                     const RuntimeConfig* override_cfg = nullptr);

DispatchDecision select_vector_backend(size_t n,
                                       const RuntimeConfig* override_cfg = nullptr);

// Empirically calibrate BLIS vs NVXK Native GEMM crossover threshold when BLIS
// is linked; returns calibrated FLOP threshold (or existing threshold if BLIS unavailable).
double calibrate_blis_crossover();

// Unified GEMM execution routed through NVXK Core Dispatcher.
DispatchDecision gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          const RuntimeConfig* override_cfg = nullptr,
                          XK_Workspace* workspace = nullptr);

DispatchDecision gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          const RuntimeConfig* override_cfg = nullptr,
                          XK_Workspace* workspace = nullptr);

// Convenience row-major C = A * B
DispatchDecision gemm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg = nullptr,
                      XK_Workspace* workspace = nullptr);

DispatchDecision gemm(const double* A, const double* B, double* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg = nullptr,
                      XK_Workspace* workspace = nullptr);

}  // namespace dispatch
}  // namespace nvxk

#endif  // NVXK_DISPATCHER_HPP
````

## File: include/nvxk/simd.hpp
````cpp
#ifndef NVXK_SIMD_HPP
#define NVXK_SIMD_HPP

#include <nvxk/config.hpp>
#include <cstddef>
#include <string>
#include <vector>

namespace nvxk {
namespace simd {

struct SimdInfo {
    std::string backend_name = "scalar";
    bool highway_compiled = false;
    bool highway_active = false;
    std::string active_target = "Scalar";
    size_t lanes_f32 = 1;
    size_t lanes_f64 = 1;
    std::vector<std::string> supported_targets;
};

SimdInfo query_info();
bool avx512_executed();

// Portable vectorized operations (NVXK owns dispatch: Google Highway 1.4.0
// HWY_DYNAMIC_DISPATCH when enabled & beneficial, or Scalar reference fallback).
// All functions validate non-null pointers when n > 0 and safely handle
// unaligned pointers and arbitrary sizes.

void vec_add(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_add(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

void vec_sub(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_sub(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

void vec_mul(const float* a, const float* b, float* c, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_mul(const double* a, const double* b, double* c, size_t n,
             BackendKind backend = BackendKind::Auto);

// AXPY / FMA: y[i] = alpha * x[i] + y[i]
void vec_axpy(float alpha, const float* x, float* y, size_t n,
              BackendKind backend = BackendKind::Auto);
void vec_axpy(double alpha, const double* x, double* y, size_t n,
              BackendKind backend = BackendKind::Auto);

void vec_scale(float alpha, const float* x, float* y, size_t n,
               BackendKind backend = BackendKind::Auto);
void vec_scale(double alpha, const double* x, double* y, size_t n,
               BackendKind backend = BackendKind::Auto);

float dot(const float* a, const float* b, size_t n,
          BackendKind backend = BackendKind::Auto);
double dot(const double* a, const double* b, size_t n,
           BackendKind backend = BackendKind::Auto);

float l2_norm(const float* x, size_t n,
              BackendKind backend = BackendKind::Auto);
double l2_norm(const double* x, size_t n,
               BackendKind backend = BackendKind::Auto);

float sum(const float* x, size_t n,
          BackendKind backend = BackendKind::Auto);
double sum(const double* x, size_t n,
           BackendKind backend = BackendKind::Auto);

float max_val(const float* x, size_t n,
              BackendKind backend = BackendKind::Auto);
double max_val(const double* x, size_t n,
               BackendKind backend = BackendKind::Auto);

// Fully vectorized transcendental, activation & normalization kernels (v5)
void vec_exp(const float* x, float* y, size_t n,
             BackendKind backend = BackendKind::Auto);
void vec_sigmoid(const float* x, float* y, size_t n,
                 BackendKind backend = BackendKind::Auto);
void relu(const float* x, float* y, size_t n,
          BackendKind backend = BackendKind::Auto);
void gelu_approx(const float* x, float* y, size_t n,
                 BackendKind backend = BackendKind::Auto);
void softmax(const float* x, float* y, size_t n,
             BackendKind backend = BackendKind::Auto);
void layernorm(const float* x, float* y, size_t n, float eps = 1e-5f,
               const float* gamma = nullptr, const float* beta = nullptr,
               BackendKind backend = BackendKind::Auto);

// Row-major GEMV: y = alpha * A(M x K) * x(K) + beta * y(M)
void gemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
          const float* x, float beta, float* y,
          BackendKind backend = BackendKind::Auto,
          int max_threads_override = 0);
void gemv(size_t M, size_t K, double alpha, const double* A, size_t lda,
          const double* x, double beta, double* y,
          BackendKind backend = BackendKind::Auto,
          int max_threads_override = 0);

}  // namespace simd
}  // namespace nvxk

#endif  // NVXK_SIMD_HPP
````

## File: include/nvxk/topology.hpp
````cpp
#ifndef NVXK_TOPOLOGY_HPP
#define NVXK_TOPOLOGY_HPP

#include <cstddef>
#include <string>
#include <vector>

namespace nvxk {
namespace topology {

struct CacheLevelInfo {
    int level = 0;              // 1, 2, 3
    std::string type;           // "Data", "Instruction", "Unified"
    size_t size_bytes = 0;
    size_t line_size_bytes = 64;
    int associativity = 0;
    int shared_by_pus = 1;
};

struct TopologyInfo {
    std::string backend_name = "native-fallback";
    bool hwloc_compiled = false;
    bool hwloc_active = false;
    int packages = 1;
    int physical_cores = 1;
    int logical_pus = 1;
    int numa_nodes = 1;
    size_t l1d_bytes = 32 * 1024;
    size_t l2_bytes = 256 * 1024;
    size_t l3_bytes = 4 * 1024 * 1024;
    size_t cache_line_bytes = 64;
    double smt_ratio = 1.0;
    bool affinity_supported = false;
    bool numa_supported = false;
    std::vector<int> physical_core_os_ids;
    std::vector<CacheLevelInfo> caches;
};

// Discover hardware topology via hwloc (if enabled & functional) or native fallback.
TopologyInfo discover();

// Cached process-wide topology snapshot (thread-safe).
const TopologyInfo& cached_topology();

// Query raw hwloc hardware overrides without calling XK_detect_hardware (avoids recursion).
bool query_hwloc_overrides(int& physical_cores, int& logical_pus,
                           size_t& l1d_bytes, size_t& l2_bytes, size_t& l3_bytes) noexcept;

// Pin the calling thread to the i-th physical core (modulo physical_cores).
// Returns true if pinning succeeded, false if unsupported or declined (never throws).
bool pin_current_thread_to_core(int core_index) noexcept;

// Pin an OpenMP thread team (1 thread per physical core when possible).
// Returns number of threads successfully pinned (0 if OpenMP or affinity unavailable).
int pin_openmp_team(int num_threads) noexcept;

// NUMA-aware aligned memory allocation (uses hwloc_alloc_membind on multi-NUMA
// systems when hwloc is active, and 64-byte aligned OS allocation otherwise).
void* alloc_numa_aligned(size_t bytes, size_t alignment = 64, int numa_node = -1) noexcept;
void free_numa_aligned(void* ptr, size_t bytes) noexcept;

// Human-readable multi-line topology diagnostic summary.
std::string format_summary(const TopologyInfo& info);

}  // namespace topology
}  // namespace nvxk

#endif  // NVXK_TOPOLOGY_HPP
````

## File: include/nvxk/unified.hpp
````cpp
#ifndef NVXK_UNIFIED_HPP
#define NVXK_UNIFIED_HPP

#include <nvxk.h>
#include <nvxk/config.hpp>
#include <nvxk/topology.hpp>
#include <nvxk/simd.hpp>
#include <nvxk/blas_backend.hpp>
#include <nvxk/dispatcher.hpp>

#endif  // NVXK_UNIFIED_HPP
````

## File: include/nvxk_c.h
````c
#ifndef NVXK_C_H
#define NVXK_C_H

#include <stddef.h>
#include <stdint.h>

#define NVXK_VERSION_MAJOR 5
#define NVXK_VERSION_MINOR 0
#define NVXK_VERSION_PATCH 0

#if defined(_WIN32) || defined(__CYGWIN__)
  #if defined(NVXK_BUILDING_DLL)
    #define NVXK_API __declspec(dllexport)
  #elif defined(NVXK_USING_DLL)
    #define NVXK_API __declspec(dllimport)
  #else
    #define NVXK_API
  #endif
#elif defined(__GNUC__) || defined(__clang__)
  #define NVXK_API __attribute__((visibility("default")))
#else
  #define NVXK_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Return codes for the stable C ABI (0 = success, negative = error)
#define NVXK_OK               0
#define NVXK_ERR_INVALID_ARG -1
#define NVXK_ERR_LENGTH      -2
#define NVXK_ERR_OOM         -3
#define NVXK_ERR_OVERFLOW    -4
#define NVXK_ERR_INTERNAL    -5

// Matrix storage layout and transpose flags for generalized GEMM (v3.0+)
#define NVXK_ROW_MAJOR 0
#define NVXK_COL_MAJOR 1
#define NVXK_NO_TRANS  0
#define NVXK_TRANS     1

// Triangular / symmetric flags for BLAS Level-3 C ABI (v5)
#define NVXK_LOWER     0
#define NVXK_UPPER     1
#define NVXK_NON_UNIT  0
#define NVXK_UNIT      1

// POD hardware capability snapshot for C/FFI callers (v3.0+)
typedef struct nvxk_hw_info_t {
    int physical_cores;
    int logical_threads;
    size_t l1d_bytes;
    size_t l2_bytes;
    size_t l3_bytes;
    int has_avx2;
    int has_fma;
    int has_avx512f;
    int has_neon;
    int has_asm_kernel;
    char vendor[32];
    char brand[64];
} nvxk_hw_info_t;

// Version queries (v3.0+)
NVXK_API int nvxk_version_major(void);
NVXK_API int nvxk_version_minor(void);
NVXK_API int nvxk_version_patch(void);
NVXK_API const char* nvxk_version_string(void);

// Query runtime CPU AVX2+FMA capability (1 = supported, 0 = scalar fallback)
NVXK_API int nvxk_has_avx2_fma(void);

// Query hardware topology and ISA capabilities into caller-provided struct (v3.0+)
NVXK_API int nvxk_get_hw_info(nvxk_hw_info_t* out_info);

// Run bounded hardware calibration and activate the resulting profile
NVXK_API int nvxk_calibrate(double budget_ms);

// Adaptive single-precision GEMM: C(MxN) = A(MxK) * B(KxN)
NVXK_API int nvxk_sgemm(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used);

// Manual thread-count single-precision GEMM
NVXK_API int nvxk_sgemm_manual(const float* A, const float* B, float* C,
                               size_t M, size_t K, size_t N,
                               int threads, int* out_threads_used);

// Generalized BLAS-style single-precision GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// threads <= 0 selects Auto planner mode; threads > 0 selects Manual mode.
NVXK_API int nvxk_sgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           float alpha, const float* A, size_t lda,
                           const float* B, size_t ldb,
                           float beta, float* C, size_t ldc,
                           int threads, int* out_threads_used);

// Adaptive double-precision GEMM: C(MxN) = A(MxK) * B(KxN)
NVXK_API int nvxk_dgemm(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used);

// Generalized BLAS-style double-precision GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// threads <= 0 selects Auto planner mode; threads > 0 selects Manual mode.
NVXK_API int nvxk_dgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           double alpha, const double* A, size_t lda,
                           const double* B, size_t ldb,
                           double beta, double* C, size_t ldc,
                           int threads, int* out_threads_used);

// Overflow-checked int32 -> int64 GEMM
NVXK_API int nvxk_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                               size_t M, size_t K, size_t N);

// BLAS Level-3 symmetric rank-k update (RowMajor):
//   C = alpha * op(A) * op(A)^T + beta * C (uplo: NVXK_LOWER or NVXK_UPPER)
NVXK_API int nvxk_ssyrk(int uplo, int trans, size_t N, size_t K,
                        float alpha, const float* A, size_t lda,
                        float beta, float* C, size_t ldc, int threads);

NVXK_API int nvxk_dsyrk(int uplo, int trans, size_t N, size_t K,
                        double alpha, const double* A, size_t lda,
                        double beta, double* C, size_t ldc, int threads);

// BLAS Level-3 triangular solve (RowMajor, Left, Lower): L * X = alpha * B
NVXK_API int nvxk_strsm_lower_left(int unit_diag, size_t M, size_t N,
                                   float alpha, const float* L, size_t ldl,
                                   float* B, size_t ldb, int threads);

NVXK_API int nvxk_dtrsm_lower_left(int unit_diag, size_t M, size_t N,
                                   double alpha, const double* L, size_t ldl,
                                   double* B, size_t ldb, int threads);

// Runtime-dispatched SIMD / AI kernels (Highway or portable scalar fallback)
NVXK_API int nvxk_svec_add(const float* a, const float* b, float* out, size_t n);
NVXK_API int nvxk_svec_dot(const float* a, const float* b, size_t n, float* out_dot);
NVXK_API int nvxk_sgelu(const float* x, float* y, size_t n);
NVXK_API int nvxk_ssoftmax(const float* x, float* y, size_t n);
NVXK_API int nvxk_slayernorm(const float* x, float* y, size_t n, float eps,
                             const float* gamma, const float* beta);
NVXK_API int nvxk_sgemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
                        const float* x, float beta, float* y);

// Thread-local human-readable error message from the last failed C ABI call
NVXK_API const char* nvxk_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
````

## File: include/nvxk.h
````c
#ifndef NVXK_H
#define NVXK_H

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

// ============================================================================
// Phase 5/6: Hardware Discovery, Workload Analysis, Planner & Workspace Types
// ============================================================================
// Library version constants (v5)
#define NVXK_CPP_VERSION_MAJOR 5
#define NVXK_CPP_VERSION_MINOR 0
#define NVXK_CPP_VERSION_PATCH 0

enum class XK_Layout {
    RowMajor = 0,
    ColMajor = 1
};

enum class XK_Transpose {
    NoTrans = 0,
    Trans = 1
};

enum class XK_ExecMode {
    Auto = 0,
    Manual = 1
};

enum class XK_ParallelAxis {
    Auto = 0,
    None = 1,
    AxisM = 2,
    AxisN = 3
};

enum class XK_KernelKind {
    ScalarIkj = 0,
    Avx2Blis6x16 = 1,
    Avx2ThinM = 2,
    Avx2Blis6x16Asm = 3,
    Avx2ThinN = 4
};

struct XK_HardwareInfo {
    std::string vendor;
    std::string brand;
    int physical_cores;
    int logical_threads;
    size_t l1d_bytes;
    size_t l2_bytes;
    size_t l3_bytes;
    bool has_avx2;
    bool has_fma;
    bool has_avx512f;
    bool has_neon;

    XK_HardwareInfo()
        : vendor("unknown"),
          brand("unknown"),
          physical_cores(1),
          logical_threads(1),
          l1d_bytes(32 * 1024),
          l2_bytes(256 * 1024),
          l3_bytes(4 * 1024 * 1024),
          has_avx2(false),
          has_fma(false),
          has_avx512f(false),
          has_neon(false) {}
};

struct XK_HardwareProfile {
    XK_HardwareInfo hw;
    bool calibrated;
    double peak_gflops_1t;
    double mem_bandwidth_gbs;
    double omp_fork_overhead_us;
    double omp_barrier_overhead_us;
    double smt_efficiency;

    XK_HardwareProfile()
        : hw(),
          calibrated(false),
          peak_gflops_1t(80.0),
          mem_bandwidth_gbs(25.0),
          omp_fork_overhead_us(35.0),
          omp_barrier_overhead_us(6.0),
          smt_efficiency(0.12) {}
};

struct XK_WorkloadDesc {
    size_t M;
    size_t K;
    size_t N;
    size_t elem_bytes;
    size_t memory_budget_bytes;  // 0 = inherit workspace budget (default 64 MiB)
    XK_ExecMode mode;
    int manual_threads;          // used when mode == Manual (<=0 -> 1)
    size_t manual_mc;            // 0 = auto
    size_t manual_kc;            // 0 = auto
    size_t manual_nc;            // 0 = auto
    XK_ParallelAxis manual_axis;
    bool prefer_asm_kernel;      // experimental toggle for intrinsics vs inline ASM

    XK_WorkloadDesc(size_t m = 0, size_t k = 0, size_t n = 0,
                    size_t eb = sizeof(float))
        : M(m),
          K(k),
          N(n),
          elem_bytes(eb),
          memory_budget_bytes(0),
          mode(XK_ExecMode::Auto),
          manual_threads(1),
          manual_mc(0),
          manual_kc(0),
          manual_nc(0),
          manual_axis(XK_ParallelAxis::Auto),
          prefer_asm_kernel(true) {}
};

struct XK_PlanExplanation {
    double arithmetic_intensity;
    bool is_compute_bound;
    double predicted_time_us;
    double predicted_1t_time_us;
    double predicted_omp_overhead_us;
    bool smt_l2_shared;
    bool budget_clamped;
    std::string reason;

    XK_PlanExplanation()
        : arithmetic_intensity(0.0),
          is_compute_bound(true),
          predicted_time_us(0.0),
          predicted_1t_time_us(0.0),
          predicted_omp_overhead_us(0.0),
          smt_l2_shared(false),
          budget_clamped(false),
          reason() {}
};

struct XK_ExecutionPlan {
    XK_KernelKind kernel;
    XK_ParallelAxis axis;
    int threads;
    size_t mc;
    size_t kc;
    size_t nc;
    size_t required_workspace_bytes;
    XK_PlanExplanation explanation;

    XK_ExecutionPlan()
        : kernel(XK_KernelKind::ScalarIkj),
          axis(XK_ParallelAxis::None),
          threads(1),
          mc(120),
          kc(256),
          nc(1024),
          required_workspace_bytes(0),
          explanation() {}
};

class XK_Workspace {
public:
    explicit XK_Workspace(size_t memory_budget_bytes = 64 * 1024 * 1024);
    ~XK_Workspace();

    XK_Workspace(const XK_Workspace&) = delete;
    XK_Workspace& operator=(const XK_Workspace&) = delete;

    void set_memory_budget(size_t bytes);
    size_t memory_budget_bytes() const { return budget_bytes_; }
    size_t allocated_bytes() const { return b_bytes_ + a_bytes_; }

    // Pre-allocate 64-byte aligned scratchpads BEFORE entering any OpenMP parallel region.
    void prepare_f32(size_t b_floats, size_t a_floats_per_thread, int num_threads);
    void prepare_f64(size_t b_doubles, size_t a_doubles_per_thread, int num_threads);

    float* b_packed() { return static_cast<float*>(b_ptr_); }
    float* a_packed_for_thread(int tid) {
        return a_ptr_
                   ? (static_cast<float*>(a_ptr_) +
                      static_cast<size_t>(tid) * a_slot_stride_)
                   : nullptr;
    }

    double* b_packed_f64() { return static_cast<double*>(b_ptr_); }
    double* a_packed_f64_for_thread(int tid) {
        return a_ptr_
                   ? (static_cast<double*>(a_ptr_) +
                      static_cast<size_t>(tid) * a_slot_stride_)
                   : nullptr;
    }

    void release() noexcept;

private:
    void prepare_raw(size_t elem_size, size_t b_elems,
                     size_t a_elems_per_thread, int num_threads);

    size_t budget_bytes_;
    void* b_ptr_;
    size_t b_bytes_;
    void* a_ptr_;
    size_t a_bytes_;
    size_t a_slot_stride_;
};

// ============================================================================
// Hardware, Profile & Planner APIs
// ============================================================================
XK_HardwareInfo XK_detect_hardware();
XK_HardwareProfile XK_default_hardware_profile();
XK_HardwareProfile XK_calibrate_hardware(double budget_ms = 200.0);
bool XK_save_hardware_profile(const XK_HardwareProfile& profile,
                              const std::string& path);
bool XK_load_hardware_profile(const std::string& path,
                              XK_HardwareProfile& out_profile);
void XK_set_active_profile(const XK_HardwareProfile& profile);
XK_HardwareProfile XK_get_active_profile();

XK_ExecutionPlan XK_plan_gemm(const XK_WorkloadDesc& workload,
                              const XK_HardwareProfile& profile);

XK_ExecutionPlan XK_gemm_ex(const float* A, const float* B, float* C,
                            const XK_WorkloadDesc& workload,
                            XK_Workspace* workspace = nullptr,
                            const XK_HardwareProfile* profile = nullptr,
                            int* actual_thread_count = nullptr);

XK_ExecutionPlan XK_gemm_f64_ex(const double* A, const double* B, double* C,
                                const XK_WorkloadDesc& workload,
                                XK_Workspace* workspace = nullptr,
                                const XK_HardwareProfile* profile = nullptr,
                                int* actual_thread_count = nullptr);

// Generalized BLAS-style GEMM (v3.0+):
//   C = alpha * op(A) * op(B) + beta * C
// Supports RowMajor/ColMajor, NoTrans/Trans, arbitrary lda/ldb/ldc, alpha/beta,
// NaN-safe beta == 0, and zero-overhead fast-path routing to BLIS/ASM/Thin-M kernels.
XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              float alpha, const float* A, size_t lda,
                              const float* B, size_t ldb,
                              float beta, float* C, size_t ldc,
                              const XK_WorkloadDesc* opts = nullptr,
                              XK_Workspace* workspace = nullptr,
                              const XK_HardwareProfile* profile = nullptr,
                              int* actual_thread_count = nullptr);

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              double alpha, const double* A, size_t lda,
                              const double* B, size_t ldb,
                              double beta, double* C, size_t ldc,
                              const XK_WorkloadDesc* opts = nullptr,
                              XK_Workspace* workspace = nullptr,
                              const XK_HardwareProfile* profile = nullptr,
                              int* actual_thread_count = nullptr);

const char* XK_version_string();

// ============================================================================
// Legacy / Core Public APIs (100% Backward-Compatible)
// ============================================================================
void vector_add_avx2(const float* a, const float* b, float* c, size_t n);
void vector_add_avx2(const double* a, const double* b, double* c, size_t n);
bool XK_has_avx2_fma();
bool XK_has_avx2_asm_kernel();

void XK_naive(const float* A, const float* B, float* C, size_t N);
void XK_ikj(const float* A, const float* B, float* C, size_t N);
void XK_avx2(const float* A, const float* B, float* C, size_t N);
void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count);
void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count, int* actual_thread_count);
void XK_auto(const float* A, const float* B, float* C, size_t N);
void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count);
void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count, int* actual_thread_count);

void XK_blocked(const float* A, const float* B, float* C, size_t N);
void XK_blocked(const float* A, const float* B, float* C, size_t N,
                size_t block_size);

void XK_gemm_avx2(const float* A, const float* B, float* C,
                  size_t M, size_t K, size_t N);
void XK_gemm_avx2(const double* A, const double* B, double* C,
                  size_t M, size_t K, size_t N);
void XK_gemm_avx2_asm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N);
void XK_gemm_blocked(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, size_t block_size = 64);
void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count);
void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count,
                 int* actual_thread_count);
void XK_gemm_packed_omp(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N, int thread_count,
                        int* actual_thread_count = 0);
#ifdef NVXK_USE_OPENBLAS
void XK_cblas_sgemm(const float* A, const float* B, float* C,
                    size_t M, size_t K, size_t N);
#endif
void XK_gemm(const float* A, const float* B, float* C,
             size_t M, size_t K, size_t N);
void XK_gemm(const double* A, const double* B, double* C,
             size_t M, size_t K, size_t N);
void XK_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                     size_t M, size_t K, size_t N);

// ============================================================================
// Internal Helpers & Template Implementations
// ============================================================================
namespace xk_detail {

template <typename T>
struct accumulator_type {
    typedef typename std::conditional<
        std::is_integral<T>::value && (sizeof(T) <= sizeof(int)),
        int64_t, T>::type type;
};

inline size_t checked_element_count(size_t rows, size_t columns) {
    if (columns != 0 && rows > std::numeric_limits<size_t>::max() / columns) {
        throw std::length_error("matrix dimensions are too large");
    }
    return rows * columns;
}

inline size_t checked_round_up(size_t value, size_t multiple) {
    if (multiple <= 1) return value;
    const size_t remainder = value % multiple;
    if (remainder == 0) return value;
    const size_t pad = multiple - remainder;
    if (value > std::numeric_limits<size_t>::max() - pad) {
        throw std::length_error("aligned capacity exceeds size_t range");
    }
    return value + pad;
}

inline void validate_ptrs(const void* A, const void* B, const void* C,
                          size_t M, size_t K, size_t N, const char* caller) {
    if ((M > 0 && K > 0 && A == nullptr) ||
        (K > 0 && N > 0 && B == nullptr) ||
        (M > 0 && N > 0 && C == nullptr)) {
        throw std::invalid_argument(std::string(caller) + ": null matrix pointer");
    }
}

inline bool ranges_overlap(const void* p1, size_t bytes1,
                           const void* p2, size_t bytes2) {
    if (bytes1 == 0 || bytes2 == 0 || p1 == nullptr || p2 == nullptr) {
        return false;
    }
    const uintptr_t s1 = reinterpret_cast<uintptr_t>(p1);
    const uintptr_t s2 = reinterpret_cast<uintptr_t>(p2);
    const uintptr_t e1 = (s1 > std::numeric_limits<uintptr_t>::max() - bytes1)
                             ? std::numeric_limits<uintptr_t>::max()
                             : (s1 + bytes1);
    const uintptr_t e2 = (s2 > std::numeric_limits<uintptr_t>::max() - bytes2)
                             ? std::numeric_limits<uintptr_t>::max()
                             : (s2 + bytes2);
    return (s1 < e2) && (s2 < e1);
}

inline void validate_no_aliasing(const void* A, const void* B, const void* C,
                                 size_t M, size_t K, size_t N,
                                 size_t elem_a, size_t elem_b, size_t elem_c,
                                 const char* caller) {
    const size_t a_bytes = checked_element_count(checked_element_count(M, K), elem_a);
    const size_t b_bytes = checked_element_count(checked_element_count(K, N), elem_b);
    const size_t c_bytes = checked_element_count(checked_element_count(M, N), elem_c);
    if (ranges_overlap(C, c_bytes, A, a_bytes) ||
        ranges_overlap(C, c_bytes, B, b_bytes)) {
        throw std::invalid_argument(
            std::string(caller) + ": output matrix C must not alias A or B");
    }
}

template <typename T>
void store_result(typename accumulator_type<T>::type value, T& output,
                  typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    if (value < static_cast<int64_t>(std::numeric_limits<T>::min()) ||
        value > static_cast<int64_t>(std::numeric_limits<T>::max())) {
        throw std::overflow_error("integer matrix result is out of range");
    }
    output = static_cast<T>(value);
}

template <typename T>
void store_result(typename accumulator_type<T>::type value, T& output,
                  typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    output = static_cast<T>(value);
}

inline int64_t add_checked(int64_t sum, int64_t product) {
    if ((product > 0 && sum > std::numeric_limits<int64_t>::max() - product) ||
        (product < 0 && sum < std::numeric_limits<int64_t>::min() - product)) {
        throw std::overflow_error("integer matrix accumulation is out of range");
    }
    return sum + product;
}

template <typename T>
typename accumulator_type<T>::type multiply_add(
    typename accumulator_type<T>::type sum, T left, T right,
    typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    const int64_t product = static_cast<int64_t>(left) * static_cast<int64_t>(right);
    return add_checked(sum, product);
}

template <typename T>
typename accumulator_type<T>::type multiply_add(
    typename accumulator_type<T>::type sum, T left, T right,
    typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    return sum + left * right;
}

template <typename T>
void gemm_ikj_impl(const T* A, const T* B, T* C, size_t M, size_t K, size_t N,
                   typename std::enable_if<std::is_integral<T>::value>::type* = 0) {
    checked_element_count(M, N);
    std::vector<typename accumulator_type<T>::type> row_sums(N, 0);
    for (size_t i = 0; i < M; ++i) {
        std::fill(row_sums.begin(), row_sums.end(), 0);
        for (size_t k = 0; k < K; ++k) {
            const T a_ik = A[i * K + k];
            for (size_t j = 0; j < N; ++j) {
                row_sums[j] = multiply_add(row_sums[j], a_ik, B[k * N + j]);
            }
        }
        for (size_t j = 0; j < N; ++j) {
            store_result(row_sums[j], C[i * N + j]);
        }
    }
}

template <typename T>
void gemm_ikj_impl(const T* A, const T* B, T* C, size_t M, size_t K, size_t N,
                   typename std::enable_if<!std::is_integral<T>::value>::type* = 0) {
    const size_t output_count = checked_element_count(M, N);
    for (size_t i = 0; i < output_count; ++i) C[i] = static_cast<T>(0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const T a_ik = A[i * K + k];
            for (size_t j = 0; j < N; ++j) {
                C[i * N + j] += a_ik * B[k * N + j];
            }
        }
    }
}

}  // namespace xk_detail

template <typename T>
void XK_gemm_naive(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    static_assert(std::is_floating_point<T>::value ||
                      (std::is_integral<T>::value && std::is_signed<T>::value &&
                       sizeof(T) <= sizeof(int)),
                  "XK_gemm supports floating-point and signed integer types up to int");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_naive");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(T), sizeof(T), sizeof(T),
                                    "XK_gemm_naive");
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            typename xk_detail::accumulator_type<T>::type sum = 0;
            for (size_t k = 0; k < K; ++k) {
                sum = xk_detail::multiply_add(sum, A[i * K + k], B[k * N + j]);
            }
            xk_detail::store_result(sum, C[i * N + j]);
        }
    }
}

template <typename T>
void XK_gemm_ikj(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    static_assert(std::is_floating_point<T>::value ||
                      (std::is_integral<T>::value && std::is_signed<T>::value &&
                       sizeof(T) <= sizeof(int)),
                  "XK_gemm supports floating-point and signed integer types up to int");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_ikj");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(T), sizeof(T), sizeof(T),
                                    "XK_gemm_ikj");
    xk_detail::gemm_ikj_impl(A, B, C, M, K, N);
}

template <typename T>
void XK_gemm(const T* A, const T* B, T* C, size_t M, size_t K, size_t N) {
    XK_gemm_ikj(A, B, C, M, K, N);
}

#endif
````

## File: src/backends/blis/nvxk_blis_backend.cpp
````cpp
#include <nvxk/blas_backend.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

#if defined(NVXK_ENABLE_BLIS)
#include <blis/blis.h>
#endif

namespace nvxk {
namespace blas {

#if defined(NVXK_ENABLE_BLIS)
namespace {
rntm_t make_thread_local_rntm(int num_threads) {
    rntm_t rntm;
    bli_rntm_init_from_global(&rntm);
    if (num_threads > 0) {
        bli_rntm_set_num_threads(static_cast<dim_t>(num_threads), &rntm);
    }
    return rntm;
}
}  // namespace
#endif


BlisInfo query_info() {
    BlisInfo info;
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    info.compiled_in = true;
    info.available = true;
    const char* ver = bli_info_get_version_str();
    info.version = ver ? std::string(ver) : std::string("BLIS (linked)");
#if defined(BLIS_ENABLE_OPENMP)
    info.threading = "openmp";
#elif defined(BLIS_ENABLE_PTHREADS)
    info.threading = "pthreads";
#else
    info.threading = "single-thread";
#endif
#else
    info.compiled_in = false;
    info.available = false;
    info.version = "not linked (NVXK_ENABLE_BLIS=OFF; fallback to NVXK native kernels)";
    info.threading = "none";
#endif
    return info;
}

bool blis_gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   float alpha, const float* A, size_t lda,
                   const float* B, size_t ldb,
                   float beta, float* C, size_t ldc,
                   int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    const trans_t ta = (trans_a == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const trans_t tb = (trans_b == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    // Zero-copy generalized stride mapping: RowMajor => (rs = ld, cs = 1), ColMajor => (rs = 1, cs = ld)
    const inc_t rsa = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(lda) : 1;
    const inc_t csa = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(lda);
    const inc_t rsb = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldb) : 1;
    const inc_t csb = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldb);
    const inc_t rsc = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldc) : 1;
    const inc_t csc = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldc);

    bli_sgemm_ex(ta, tb,
                 static_cast<dim_t>(M), static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<float*>(A), rsa, csa,
                 const_cast<float*>(B), rsb, csb,
                 &beta, C, rsc, csc, nullptr, &rntm);
    return true;
#else
    (void)layout; (void)trans_a; (void)trans_b; (void)M; (void)N; (void)K;
    (void)alpha; (void)A; (void)lda; (void)B; (void)ldb;
    (void)beta; (void)C; (void)ldc; (void)num_threads;
    return false;
#endif
}

bool blis_gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                   size_t M, size_t N, size_t K,
                   double alpha, const double* A, size_t lda,
                   const double* B, size_t ldb,
                   double beta, double* C, size_t ldc,
                   int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    const trans_t ta = (trans_a == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const trans_t tb = (trans_b == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE;
    const inc_t rsa = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(lda) : 1;
    const inc_t csa = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(lda);
    const inc_t rsb = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldb) : 1;
    const inc_t csb = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldb);
    const inc_t rsc = (layout == XK_Layout::RowMajor) ? static_cast<inc_t>(ldc) : 1;
    const inc_t csc = (layout == XK_Layout::RowMajor) ? 1 : static_cast<inc_t>(ldc);

    bli_dgemm_ex(ta, tb,
                 static_cast<dim_t>(M), static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<double*>(A), rsa, csa,
                 const_cast<double*>(B), rsb, csb,
                 &beta, C, rsc, csc, nullptr, &rntm);
    return true;
#else
    (void)layout; (void)trans_a; (void)trans_b; (void)M; (void)N; (void)K;
    (void)alpha; (void)A; (void)lda; (void)B; (void)ldb;
    (void)beta; (void)C; (void)ldc; (void)num_threads;
    return false;
#endif
}

template <typename T>
static void syrk_fallback(bool upper, XK_Transpose trans, size_t N, size_t K,
                          T alpha, const T* A, size_t lda,
                          T beta, T* C, size_t ldc) {
    if (N == 0) return;
    if (K > 0 && A == nullptr) throw std::invalid_argument("syrk: null A");
    if (C == nullptr) throw std::invalid_argument("syrk: null C");
    const size_t min_lda = (trans == XK_Transpose::NoTrans) ? K : N;
    if (K > 0 && lda < min_lda) throw std::invalid_argument("syrk: lda smaller than required inner dimension");
    if (ldc < N) throw std::invalid_argument("syrk: ldc smaller than N");
    const T zero = static_cast<T>(0);
    if (K == 0 || alpha == zero) {
        for (size_t i = 0; i < N; ++i) {
            const size_t j_start = upper ? i : 0;
            const size_t j_end = upper ? N : (i + 1);
            for (size_t j = j_start; j < j_end; ++j) {
                if (beta == zero) C[i * ldc + j] = zero;
                else if (beta != static_cast<T>(1)) C[i * ldc + j] *= beta;
            }
        }
        return;
    }
    for (size_t i = 0; i < N; ++i) {
        const size_t j_start = upper ? i : 0;
        const size_t j_end = upper ? N : (i + 1);
        for (size_t j = j_start; j < j_end; ++j) {
            double acc = 0.0;
            for (size_t k = 0; k < K; ++k) {
                const T aik = (trans == XK_Transpose::NoTrans) ? A[i * lda + k] : A[k * lda + i];
                const T ajk = (trans == XK_Transpose::NoTrans) ? A[j * lda + k] : A[k * lda + j];
                acc += static_cast<double>(aik) * static_cast<double>(ajk);
            }
            C[i * ldc + j] = (beta == zero)
                                 ? static_cast<T>(static_cast<double>(alpha) * acc)
                                 : static_cast<T>(static_cast<double>(alpha) * acc +
                                                  static_cast<double>(beta) * static_cast<double>(C[i * ldc + j]));
        }
    }
}

void syrk_f32(bool upper, XK_Transpose trans, size_t N, size_t K,
              float alpha, const float* A, size_t lda,
              float beta, float* C, size_t ldc, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_ssyrk_ex(upper ? BLIS_UPPER : BLIS_LOWER,
                 (trans == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE,
                 static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<float*>(A), static_cast<inc_t>(lda), 1,
                 &beta, C, static_cast<inc_t>(ldc), 1, nullptr, &rntm);
#else
    (void)num_threads;
    syrk_fallback<float>(upper, trans, N, K, alpha, A, lda, beta, C, ldc);
#endif
}

void syrk_f64(bool upper, XK_Transpose trans, size_t N, size_t K,
              double alpha, const double* A, size_t lda,
              double beta, double* C, size_t ldc, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_dsyrk_ex(upper ? BLIS_UPPER : BLIS_LOWER,
                 (trans == XK_Transpose::Trans) ? BLIS_TRANSPOSE : BLIS_NO_TRANSPOSE,
                 static_cast<dim_t>(N), static_cast<dim_t>(K),
                 &alpha, const_cast<double*>(A), static_cast<inc_t>(lda), 1,
                 &beta, C, static_cast<inc_t>(ldc), 1, nullptr, &rntm);
#else
    (void)num_threads;
    syrk_fallback<double>(upper, trans, N, K, alpha, A, lda, beta, C, ldc);
#endif
}

template <typename T>
static void trsm_lower_left_fallback(bool unit_diag, size_t M, size_t N,
                                     T alpha, const T* L, size_t ldl,
                                     T* B, size_t ldb) {
    if (M == 0 || N == 0) return;
    if (L == nullptr || B == nullptr) throw std::invalid_argument("trsm: null pointer");
    if (ldl < M) throw std::invalid_argument("trsm: ldl smaller than M");
    if (ldb < N) throw std::invalid_argument("trsm: ldb smaller than N");
    const T zero = static_cast<T>(0);
    if (alpha == zero) {
        for (size_t i = 0; i < M; ++i) {
            for (size_t j = 0; j < N; ++j) B[i * ldb + j] = zero;
        }
        return;
    }
    for (size_t i = 0; i < M; ++i) {
        const T diag = unit_diag ? static_cast<T>(1) : L[i * ldl + i];
        if (!unit_diag && (!std::isfinite(static_cast<double>(diag)) || diag == zero)) {
            throw std::runtime_error("trsm: singular or non-finite triangular matrix diagonal");
        }
        for (size_t j = 0; j < N; ++j) {
            double rhs = static_cast<double>(alpha) * static_cast<double>(B[i * ldb + j]);
            for (size_t k = 0; k < i; ++k) {
                rhs -= static_cast<double>(L[i * ldl + k]) * static_cast<double>(B[k * ldb + j]);
            }
            B[i * ldb + j] = static_cast<T>(rhs / static_cast<double>(diag));
        }
    }
}

void trsm_lower_left_f32(bool unit_diag, size_t M, size_t N,
                         float alpha, const float* L, size_t ldl,
                         float* B, size_t ldb, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_strsm_ex(BLIS_LEFT, BLIS_LOWER, BLIS_NO_TRANSPOSE,
                 unit_diag ? BLIS_UNIT_DIAG : BLIS_NONUNIT_DIAG,
                 static_cast<dim_t>(M), static_cast<dim_t>(N),
                 &alpha, const_cast<float*>(L), static_cast<inc_t>(ldl), 1,
                 B, static_cast<inc_t>(ldb), 1, nullptr, &rntm);
#else
    (void)num_threads;
    trsm_lower_left_fallback<float>(unit_diag, M, N, alpha, L, ldl, B, ldb);
#endif
}

void trsm_lower_left_f64(bool unit_diag, size_t M, size_t N,
                         double alpha, const double* L, size_t ldl,
                         double* B, size_t ldb, int num_threads) {
#if defined(NVXK_ENABLE_BLIS)
    bli_init_auto();
    rntm_t rntm = make_thread_local_rntm(num_threads);
    bli_dtrsm_ex(BLIS_LEFT, BLIS_LOWER, BLIS_NO_TRANSPOSE,
                 unit_diag ? BLIS_UNIT_DIAG : BLIS_NONUNIT_DIAG,
                 static_cast<dim_t>(M), static_cast<dim_t>(N),
                 &alpha, const_cast<double*>(L), static_cast<inc_t>(ldl), 1,
                 B, static_cast<inc_t>(ldb), 1, nullptr, &rntm);
#else
    (void)num_threads;
    trsm_lower_left_fallback<double>(unit_diag, M, N, alpha, L, ldl, B, ldb);
#endif
}

}  // namespace blas
}  // namespace nvxk
````

## File: src/backends/highway/nvxk_highway_backend.cpp
````cpp
#include <nvxk/simd.hpp>
#include <nvxk.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

#if (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#include <immintrin.h>
#define NVXK_NATIVE_X86_AVX2 1
#define NVXK_NATIVE_AVX2 __attribute__((target("avx2")))
#else
#define NVXK_NATIVE_X86_AVX2 0
#define NVXK_NATIVE_AVX2
#endif

#if defined(NVXK_ENABLE_HIGHWAY)
#undef HWY_TARGET_INCLUDE
#define HWY_TARGET_INCLUDE "backends/highway/nvxk_highway_kernels-inl.h"
#include "hwy/foreach_target.h"
#include "backends/highway/nvxk_highway_kernels-inl.h"
#endif

namespace nvxk {
namespace simd {

namespace {

#if defined(NVXK_ENABLE_HIGHWAY)
HWY_EXPORT(GetLanesF32);
HWY_EXPORT(GetLanesF64);
HWY_EXPORT(VecAddF32);
HWY_EXPORT(VecAddF64);
HWY_EXPORT(VecSubF32);
HWY_EXPORT(VecSubF64);
HWY_EXPORT(VecMulF32);
HWY_EXPORT(VecMulF64);
HWY_EXPORT(VecAxpyF32);
HWY_EXPORT(VecAxpyF64);
HWY_EXPORT(VecScaleF32);
HWY_EXPORT(VecScaleF64);
HWY_EXPORT(DotF32);
HWY_EXPORT(DotF64);
HWY_EXPORT(SumF32);
HWY_EXPORT(SumF64);
HWY_EXPORT(MaxValF32);
HWY_EXPORT(MaxValF64);
HWY_EXPORT(ReluF32);
HWY_EXPORT(VecExpF32);
HWY_EXPORT(VecSigmoidF32);
HWY_EXPORT(GeluApproxF32);
HWY_EXPORT(SoftmaxF32);
HWY_EXPORT(LayerNormF32);
HWY_EXPORT(GemvF32);
HWY_EXPORT(GemvF64);
#endif

std::atomic<bool> g_hwy_avx512_executed{false};

inline bool should_use_highway(size_t n, BackendKind requested) {
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)n; (void)requested;
    return false;
#else
    if (requested == BackendKind::Scalar) return false;
    bool use = false;
    if (requested == BackendKind::Highway) {
        use = true;
    } else {
        const RuntimeConfig cfg = get_runtime_config();
        if (cfg.vector_backend == BackendKind::Scalar) return false;
        use = (cfg.vector_backend == BackendKind::Highway) || (n >= cfg.highway_min_elems_threshold);
    }
    if (use) {
        static const bool kIsAvx512 = []() {
            const auto info = query_info();
            return info.highway_compiled &&
                   (info.lanes_f32 >= 16 || info.active_target.find("AVX3") != std::string::npos);
        }();
        if (kIsAvx512) {
            g_hwy_avx512_executed.store(true, std::memory_order_relaxed);
        }
    }
    return use;
#endif
}

#if NVXK_NATIVE_X86_AVX2
inline bool should_use_native_avx2(size_t n, BackendKind requested) {
    if (n < 32 || requested == BackendKind::Scalar) return false;
    if (requested == BackendKind::Highway) return false;
    const RuntimeConfig cfg = get_runtime_config();
    if (cfg.vector_backend == BackendKind::Scalar) return false;
    if (cfg.vector_backend == BackendKind::Highway) return false;
    static const bool supported = []() {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx2") != 0;
    }();
    return supported;
}

static NVXK_NATIVE_AVX2 void native_vec_add_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_add_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_add_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_add_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_add_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_add_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_add_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_add_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_add_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_add_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_add_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_add_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_sub_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_sub_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_sub_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_sub_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_sub_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_sub_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_sub_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_sub_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_sub_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_sub_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_sub_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_sub_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_mul_avx2_f32(const float* a, const float* b, float* c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(c + i,      _mm256_mul_ps(_mm256_loadu_ps(a + i),      _mm256_loadu_ps(b + i)));
        _mm256_storeu_ps(c + i + 8,  _mm256_mul_ps(_mm256_loadu_ps(a + i + 8),  _mm256_loadu_ps(b + i + 8)));
        _mm256_storeu_ps(c + i + 16, _mm256_mul_ps(_mm256_loadu_ps(a + i + 16), _mm256_loadu_ps(b + i + 16)));
        _mm256_storeu_ps(c + i + 24, _mm256_mul_ps(_mm256_loadu_ps(a + i + 24), _mm256_loadu_ps(b + i + 24)));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(c + i, _mm256_mul_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}

static NVXK_NATIVE_AVX2 void native_vec_mul_avx2_f64(const double* a, const double* b, double* c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(c + i,      _mm256_mul_pd(_mm256_loadu_pd(a + i),      _mm256_loadu_pd(b + i)));
        _mm256_storeu_pd(c + i + 4,  _mm256_mul_pd(_mm256_loadu_pd(a + i + 4),  _mm256_loadu_pd(b + i + 4)));
        _mm256_storeu_pd(c + i + 8,  _mm256_mul_pd(_mm256_loadu_pd(a + i + 8),  _mm256_loadu_pd(b + i + 8)));
        _mm256_storeu_pd(c + i + 12, _mm256_mul_pd(_mm256_loadu_pd(a + i + 12), _mm256_loadu_pd(b + i + 12)));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(c + i, _mm256_mul_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}
#endif

inline void check_ptr(const void* p, size_t n, const char* caller) {
    if (n > 0 && p == nullptr) {
        throw std::invalid_argument(std::string(caller) + ": null pointer with non-zero length");
    }
}

}  // namespace

bool avx512_executed() {
    return g_hwy_avx512_executed.load(std::memory_order_relaxed);
}

SimdInfo query_info() {
    SimdInfo info;
#if defined(NVXK_ENABLE_HIGHWAY)
    info.highway_compiled = true;
    info.highway_active = true;
    info.backend_name = "Google Highway 1.4.0 (HWY_DYNAMIC_DISPATCH + hwy/contrib/math)";
    const std::vector<int64_t> targets = hwy::SupportedAndGeneratedTargets();
    if (!targets.empty()) {
        info.active_target = hwy::TargetName(targets.front());
        for (int64_t t : targets) info.supported_targets.push_back(hwy::TargetName(t));
    } else {
        info.active_target = "Scalar";
        info.supported_targets.push_back("Scalar");
    }
    info.lanes_f32 = HWY_DYNAMIC_DISPATCH(GetLanesF32)();
    info.lanes_f64 = HWY_DYNAMIC_DISPATCH(GetLanesF64)();
#else
    info.highway_compiled = false;
    info.highway_active = false;
    info.backend_name = "scalar-fallback";
    info.active_target = "Scalar";
    info.lanes_f32 = 1;
    info.lanes_f64 = 1;
    info.supported_targets.push_back("Scalar");
#endif
    return info;
}

void vec_add(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_add"); check_ptr(b, n, "vec_add"); check_ptr(c, n, "vec_add");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_add_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAddF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vec_add(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_add"); check_ptr(b, n, "vec_add"); check_ptr(c, n, "vec_add");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_add_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAddF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vec_sub(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_sub"); check_ptr(b, n, "vec_sub"); check_ptr(c, n, "vec_sub");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_sub_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSubF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] - b[i];
}

void vec_sub(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_sub"); check_ptr(b, n, "vec_sub"); check_ptr(c, n, "vec_sub");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_sub_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSubF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] - b[i];
}

void vec_mul(const float* a, const float* b, float* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_mul"); check_ptr(b, n, "vec_mul"); check_ptr(c, n, "vec_mul");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_mul_avx2_f32(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecMulF32)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] * b[i];
}

void vec_mul(const double* a, const double* b, double* c, size_t n, BackendKind backend) {
    check_ptr(a, n, "vec_mul"); check_ptr(b, n, "vec_mul"); check_ptr(c, n, "vec_mul");
    if (n == 0) return;
#if NVXK_NATIVE_X86_AVX2
    if (should_use_native_avx2(n, backend)) {
        native_vec_mul_avx2_f64(a, b, c, n);
        return;
    }
#endif
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecMulF64)(a, b, c, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] * b[i];
}

void vec_axpy(float alpha, const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_axpy"); check_ptr(y, n, "vec_axpy");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAxpyF32)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void vec_axpy(double alpha, const double* x, double* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_axpy"); check_ptr(y, n, "vec_axpy");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecAxpyF64)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void vec_scale(float alpha, const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_scale"); check_ptr(y, n, "vec_scale");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecScaleF32)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i];
}

void vec_scale(double alpha, const double* x, double* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_scale"); check_ptr(y, n, "vec_scale");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecScaleF64)(alpha, x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = alpha * x[i];
}

float dot(const float* a, const float* b, size_t n, BackendKind backend) {
    check_ptr(a, n, "dot"); check_ptr(b, n, "dot");
    if (n == 0) return 0.0f;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(DotF32)(a, b, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += static_cast<double>(a[i]) * static_cast<double>(b[i]);
    return static_cast<float>(acc);
}

double dot(const double* a, const double* b, size_t n, BackendKind backend) {
    check_ptr(a, n, "dot"); check_ptr(b, n, "dot");
    if (n == 0) return 0.0;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(DotF64)(a, b, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += a[i] * b[i];
    return acc;
}

float l2_norm(const float* x, size_t n, BackendKind backend) {
    return std::sqrt(dot(x, x, n, backend));
}

double l2_norm(const double* x, size_t n, BackendKind backend) {
    return std::sqrt(dot(x, x, n, backend));
}

float sum(const float* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "sum");
    if (n == 0) return 0.0f;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(SumF32)(x, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += static_cast<double>(x[i]);
    return static_cast<float>(acc);
}

double sum(const double* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "sum");
    if (n == 0) return 0.0;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(SumF64)(x, n);
#endif
    double acc = 0.0;
    for (size_t i = 0; i < n; ++i) acc += x[i];
    return acc;
}

float max_val(const float* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "max_val");
    if (n == 0) return -std::numeric_limits<float>::infinity();
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(MaxValF32)(x, n);
#endif
    float best = x[0];
    for (size_t i = 1; i < n; ++i) if (x[i] > best) best = x[i];
    return best;
}

double max_val(const double* x, size_t n, BackendKind backend) {
    check_ptr(x, n, "max_val");
    if (n == 0) return -std::numeric_limits<double>::infinity();
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) return HWY_DYNAMIC_DISPATCH(MaxValF64)(x, n);
#endif
    double best = x[0];
    for (size_t i = 1; i < n; ++i) if (x[i] > best) best = x[i];
    return best;
}

void vec_exp(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_exp"); check_ptr(y, n, "vec_exp");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecExpF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = std::exp(x[i]);
}

void vec_sigmoid(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "vec_sigmoid"); check_ptr(y, n, "vec_sigmoid");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(VecSigmoidF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = 1.0f / (1.0f + std::exp(-x[i]));
}

void relu(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "relu"); check_ptr(y, n, "relu");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(ReluF32)(x, y, n); return; }
#endif
    for (size_t i = 0; i < n; ++i) y[i] = (x[i] > 0.0f) ? x[i] : 0.0f;
}

void gelu_approx(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "gelu_approx"); check_ptr(y, n, "gelu_approx");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(GeluApproxF32)(x, y, n); return; }
#endif
    constexpr float kSqrt2OverPi = 0.7978845608028654f;
    constexpr float kCoeff = 0.044715f;
    for (size_t i = 0; i < n; ++i) {
        const float v = x[i];
        const float inner = kSqrt2OverPi * (v + kCoeff * v * v * v);
        y[i] = 0.5f * v * (1.0f + std::tanh(inner));
    }
}

void softmax(const float* x, float* y, size_t n, BackendKind backend) {
    check_ptr(x, n, "softmax"); check_ptr(y, n, "softmax");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) { HWY_DYNAMIC_DISPATCH(SoftmaxF32)(x, y, n); return; }
#endif
    const float m = max_val(x, n, BackendKind::Scalar);
    if (!std::isfinite(m)) {
        if (std::isnan(m)) {
            for (size_t i = 0; i < n; ++i) y[i] = m;
        } else if (m < 0.0f) {
            for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
        } else {
            size_t inf_cnt = 0;
            for (size_t i = 0; i < n; ++i) {
                if (x[i] == m) ++inf_cnt;
            }
            const float val = (inf_cnt > 0) ? (1.0f / static_cast<float>(inf_cnt)) : 0.0f;
            for (size_t i = 0; i < n; ++i) y[i] = (x[i] == m) ? val : 0.0f;
        }
        return;
    }
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const float e = std::exp(x[i] - m);
        y[i] = e;
        s += static_cast<double>(e);
    }
    if (std::isfinite(s) && s > 0.0) {
        const float inv = static_cast<float>(1.0 / s);
        for (size_t i = 0; i < n; ++i) y[i] *= inv;
    } else {
        for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
    }
}

void layernorm(const float* x, float* y, size_t n, float eps,
               const float* gamma, const float* beta, BackendKind backend) {
    check_ptr(x, n, "layernorm"); check_ptr(y, n, "layernorm");
    if (n == 0) return;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(n, backend)) {
        HWY_DYNAMIC_DISPATCH(LayerNormF32)(x, y, n, eps, gamma, beta);
        return;
    }
#endif
    double mean = 0.0;
    for (size_t i = 0; i < n; ++i) mean += static_cast<double>(x[i]);
    mean /= static_cast<double>(n);
    double var = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double d = static_cast<double>(x[i]) - mean;
        var += d * d;
    }
    var /= static_cast<double>(n);
    const double denom = var + static_cast<double>(eps);
    const double inv_std = (denom > 0.0 && std::isfinite(denom)) ? (1.0 / std::sqrt(denom)) : 0.0;
    for (size_t i = 0; i < n; ++i) {
        double v = (static_cast<double>(x[i]) - mean) * inv_std;
        if (gamma) v *= static_cast<double>(gamma[i]);
        if (beta) v += static_cast<double>(beta[i]);
        y[i] = static_cast<float>(v);
    }
}

void gemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
          const float* x, float beta, float* y, BackendKind backend,
          int max_threads_override) {
    if (M == 0) return;
    if (K > 0) { check_ptr(A, M * K, "gemv"); check_ptr(x, K, "gemv"); }
    check_ptr(y, M, "gemv");
    if (lda < K) throw std::invalid_argument("gemv: lda < K");
    (void)max_threads_override;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(K, backend)) {
        HWY_DYNAMIC_DISPATCH(GemvF32)(M, K, alpha, A, lda, x, beta, y);
        return;
    }
#endif
    for (size_t i = 0; i < M; ++i) {
        double acc = 0.0;
        const float* row = A + i * lda;
        for (size_t k = 0; k < K; ++k) acc += static_cast<double>(row[k]) * static_cast<double>(x[k]);
        y[i] = (beta == 0.0f) ? static_cast<float>(alpha * acc)
                              : static_cast<float>(alpha * acc + beta * y[i]);
    }
}

void gemv(size_t M, size_t K, double alpha, const double* A, size_t lda,
          const double* x, double beta, double* y, BackendKind backend,
          int max_threads_override) {
    if (M == 0) return;
    if (K > 0) { check_ptr(A, M * K, "gemv"); check_ptr(x, K, "gemv"); }
    check_ptr(y, M, "gemv");
    if (lda < K) throw std::invalid_argument("gemv: lda < K");
    (void)max_threads_override;
#if !defined(NVXK_ENABLE_HIGHWAY)
    (void)backend;
#else
    if (should_use_highway(K, backend)) {
        HWY_DYNAMIC_DISPATCH(GemvF64)(M, K, alpha, A, lda, x, beta, y);
        return;
    }
#endif
    for (size_t i = 0; i < M; ++i) {
        double acc = 0.0;
        const double* row = A + i * lda;
        for (size_t k = 0; k < K; ++k) acc += row[k] * x[k];
        y[i] = (beta == 0.0) ? (alpha * acc) : (alpha * acc + beta * y[i]);
    }
}

}  // namespace simd
}  // namespace nvxk
````

## File: src/backends/highway/nvxk_highway_kernels-inl.h
````c
// Google Highway 1.4.0 SIMD Kernels for NVXK Unified Computing Engine v5
// Compiled across all supported ISA targets via hwy/foreach_target.h for runtime dispatch.

#if defined(NVXK_HIGHWAY_KERNELS_INL_H_) == defined(HWY_TARGET_TOGGLE)
#ifdef NVXK_HIGHWAY_KERNELS_INL_H_
#undef NVXK_HIGHWAY_KERNELS_INL_H_
#else
#define NVXK_HIGHWAY_KERNELS_INL_H_
#endif

#include <cmath>
#include <nvxk/config.hpp>
#include <nvxk.h>
#if defined(_OPENMP)
#include <omp.h>
#endif
#include <cstddef>
#include <limits>
#include "hwy/highway.h"
#include "hwy/contrib/math/math-inl.h"

HWY_BEFORE_NAMESPACE();
namespace nvxk {
namespace simd {
namespace HWY_NAMESPACE {

namespace hn = hwy::HWY_NAMESPACE;

size_t GetLanesF32() {
    const hn::ScalableTag<float> d;
    return hn::Lanes(d);
}

size_t GetLanesF64() {
    const hn::ScalableTag<double> d;
    return hn::Lanes(d);
}

template <typename T>
void VecAddImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Add(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

void VecAddF32(const float* a, const float* b, float* c, size_t n) { VecAddImpl(a, b, c, n); }
void VecAddF64(const double* a, const double* b, double* c, size_t n) { VecAddImpl(a, b, c, n); }

template <typename T>
void VecSubImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Sub(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] - b[i];
}

void VecSubF32(const float* a, const float* b, float* c, size_t n) { VecSubImpl(a, b, c, n); }
void VecSubF64(const double* a, const double* b, double* c, size_t n) { VecSubImpl(a, b, c, n); }

template <typename T>
void VecMulImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b,
                T* HWY_RESTRICT c, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(hn::LoadU(d, a + i), hn::LoadU(d, b + i)), d, c + i);
    }
    for (; i < n; ++i) c[i] = a[i] * b[i];
}

void VecMulF32(const float* a, const float* b, float* c, size_t n) { VecMulImpl(a, b, c, n); }
void VecMulF64(const double* a, const double* b, double* c, size_t n) { VecMulImpl(a, b, c, n); }

template <typename T>
void VecAxpyImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::MulAdd(va, hn::LoadU(d, x + i), hn::LoadU(d, y + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i] + y[i];
}

void VecAxpyF32(float alpha, const float* x, float* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }
void VecAxpyF64(double alpha, const double* x, double* y, size_t n) { VecAxpyImpl(alpha, x, y, n); }

template <typename T>
void VecScaleImpl(T alpha, const T* HWY_RESTRICT x, T* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    const auto va = hn::Set(d, alpha);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Mul(va, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = alpha * x[i];
}

void VecScaleF32(float alpha, const float* x, float* y, size_t n) { VecScaleImpl(alpha, x, y, n); }
void VecScaleF64(double alpha, const double* x, double* y, size_t n) { VecScaleImpl(alpha, x, y, n); }

template <typename T>
T DotImpl(const T* HWY_RESTRICT a, const T* HWY_RESTRICT b, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a + i + N), hn::LoadU(d, b + i + N), acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a + i + 2 * N), hn::LoadU(d, b + i + 2 * N), acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a + i + 3 * N), hn::LoadU(d, b + i + 3 * N), acc3);
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::MulAdd(hn::LoadU(d, a + i), hn::LoadU(d, b + i), acc0);
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += a[i] * b[i];
    return total;
}

float DotF32(const float* a, const float* b, size_t n) { return DotImpl(a, b, n); }
double DotF64(const double* a, const double* b, size_t n) { return DotImpl(a, b, n); }

template <typename T>
T SumImpl(const T* HWY_RESTRICT x, size_t n) {
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t i = 0;
    for (; i + 4 * N <= n; i += 4 * N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
        acc1 = hn::Add(acc1, hn::LoadU(d, x + i + N));
        acc2 = hn::Add(acc2, hn::LoadU(d, x + i + 2 * N));
        acc3 = hn::Add(acc3, hn::LoadU(d, x + i + 3 * N));
    }
    acc0 = hn::Add(hn::Add(acc0, acc1), hn::Add(acc2, acc3));
    for (; i + N <= n; i += N) {
        acc0 = hn::Add(acc0, hn::LoadU(d, x + i));
    }
    T total = hn::ReduceSum(d, acc0);
    for (; i < n; ++i) total += x[i];
    return total;
}

float SumF32(const float* x, size_t n) { return SumImpl(x, n); }
double SumF64(const double* x, size_t n) { return SumImpl(x, n); }

template <typename T>
T MaxValImpl(const T* HWY_RESTRICT x, size_t n) {
    if (n == 0) return -std::numeric_limits<T>::infinity();
    const hn::ScalableTag<T> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    T best = x[0];
    if (n >= N) {
        auto vmax = hn::LoadU(d, x);
        i = N;
        for (; i + N <= n; i += N) {
            vmax = hn::Max(vmax, hn::LoadU(d, x + i));
        }
        best = hn::ReduceMax(d, vmax);
    }
    for (; i < n; ++i) {
        if (x[i] > best) best = x[i];
    }
    return best;
}

float MaxValF32(const float* x, size_t n) { return MaxValImpl(x, n); }
double MaxValF64(const double* x, size_t n) { return MaxValImpl(x, n); }

void ReluF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vzero = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Max(hn::LoadU(d, x + i), vzero), d, y + i);
    }
    for (; i < n; ++i) y[i] = (x[i] > 0.0f) ? x[i] : 0.0f;
}

void VecExpF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        hn::StoreU(hn::Exp(d, hn::LoadU(d, x + i)), d, y + i);
    }
    for (; i < n; ++i) y[i] = std::exp(x[i]);
}

void VecSigmoidF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vone = hn::Set(d, 1.0f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto eneg = hn::Exp(d, hn::Neg(vx));
        hn::StoreU(hn::Div(vone, hn::Add(vone, eneg)), d, y + i);
    }
    for (; i < n; ++i) y[i] = 1.0f / (1.0f + std::exp(-x[i]));
}

void GeluApproxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vhalf = hn::Set(d, 0.5f);
    const auto vone = hn::Set(d, 1.0f);
    const auto vsqrt2pi = hn::Set(d, 0.7978845608028654f);
    const auto vcoeff = hn::Set(d, 0.044715f);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto vx = hn::LoadU(d, x + i);
        const auto vx3 = hn::Mul(hn::Mul(vx, vx), vx);
        const auto inner = hn::Mul(vsqrt2pi, hn::MulAdd(vcoeff, vx3, vx));
        const auto th = hn::Tanh(d, inner);
        hn::StoreU(hn::Mul(hn::Mul(vhalf, vx), hn::Add(vone, th)), d, y + i);
    }
    for (; i < n; ++i) {
        const float v = x[i];
        const float inner = 0.7978845608028654f * (v + 0.044715f * v * v * v);
        y[i] = 0.5f * v * (1.0f + std::tanh(inner));
    }
}

void SoftmaxF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n) {
    if (n == 0) return;
    const float m = MaxValImpl(x, n);
    if (!std::isfinite(m)) {
        if (std::isnan(m)) {
            for (size_t i = 0; i < n; ++i) y[i] = m;
        } else if (m < 0.0f) {
            for (size_t i = 0; i < n; ++i) y[i] = 0.0f;
        } else {
            size_t inf_cnt = 0;
            for (size_t i = 0; i < n; ++i) {
                if (x[i] == m) ++inf_cnt;
            }
            const float val = (inf_cnt > 0) ? (1.0f / static_cast<float>(inf_cnt)) : 0.0f;
            for (size_t i = 0; i < n; ++i) y[i] = (x[i] == m) ? val : 0.0f;
        }
        return;
    }
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    const auto vm = hn::Set(d, m);
    auto vsum = hn::Zero(d);
    size_t i = 0;
    for (; i + N <= n; i += N) {
        const auto ve = hn::Exp(d, hn::Sub(hn::LoadU(d, x + i), vm));
        hn::StoreU(ve, d, y + i);
        vsum = hn::Add(vsum, ve);
    }
    double total = static_cast<double>(hn::ReduceSum(d, vsum));
    for (; i < n; ++i) {
        const float e = std::exp(x[i] - m);
        y[i] = e;
        total += static_cast<double>(e);
    }
    if (std::isfinite(total) && total > 0.0) {
        const float inv = static_cast<float>(1.0 / total);
        const auto vinv = hn::Set(d, inv);
        size_t j = 0;
        for (; j + N <= n; j += N) {
            hn::StoreU(hn::Mul(hn::LoadU(d, y + j), vinv), d, y + j);
        }
        for (; j < n; ++j) y[j] *= inv;
    } else {
        for (size_t j = 0; j < n; ++j) y[j] = 0.0f;
    }
}

void LayerNormF32(const float* HWY_RESTRICT x, float* HWY_RESTRICT y, size_t n,
                  float eps, const float* gamma, const float* beta) {
    if (n == 0) return;
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    // Shifted-center 1-pass stats (2 total passes instead of 3) with double reduction
    const float x0 = x[0];
    const auto vx0 = hn::Set(d, x0);
    double sum_dx = 0.0;
    double sum_dx2 = 0.0;
    size_t i = 0;
    constexpr size_t kChunk = 256;
    while (i < n) {
        const size_t chunk_end = (i + kChunk < n) ? (i + kChunk) : n;
        auto vsum = hn::Zero(d);
        auto vsq  = hn::Zero(d);
        for (; i + N <= chunk_end; i += N) {
            const auto dx = hn::Sub(hn::LoadU(d, x + i), vx0);
            vsum = hn::Add(vsum, dx);
            vsq  = hn::MulAdd(dx, dx, vsq);
        }
        sum_dx  += static_cast<double>(hn::ReduceSum(d, vsum));
        sum_dx2 += static_cast<double>(hn::ReduceSum(d, vsq));
        for (; i < chunk_end; ++i) {
            const double dx = static_cast<double>(x[i]) - static_cast<double>(x0);
            sum_dx  += dx;
            sum_dx2 += dx * dx;
        }
    }
    const double dn = static_cast<double>(n);
    double mean_d = 0.0;
    double var_d = 0.0;
    if (std::isfinite(sum_dx) && std::isfinite(sum_dx2)) {
        const double mean_dx = sum_dx / dn;
        mean_d = static_cast<double>(x0) + mean_dx;
        var_d = (sum_dx2 / dn) - (mean_dx * mean_dx);
    } else {
        // Fallback to exact double-precision two-pass stats when float dx*dx overflows (>1e19)
        double macc = 0.0;
        for (size_t k = 0; k < n; ++k) macc += static_cast<double>(x[k]);
        mean_d = macc / dn;
        double vacc = 0.0;
        for (size_t k = 0; k < n; ++k) {
            const double diff = static_cast<double>(x[k]) - mean_d;
            vacc += diff * diff;
        }
        var_d = vacc / dn;
    }
    if (var_d < 0.0) var_d = 0.0;
    const double denom = var_d + static_cast<double>(eps);
    const float mean = static_cast<float>(mean_d);
    const float inv_std = (denom > 0.0 && std::isfinite(denom)) ? static_cast<float>(1.0 / std::sqrt(denom)) : 0.0f;
    const auto vmean = hn::Set(d, mean);
    const auto vinv = hn::Set(d, inv_std);

    i = 0;
    if (gamma && beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::MulAdd(norm, hn::LoadU(d, gamma + i), hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i] + beta[i];
    } else if (gamma) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Mul(norm, hn::LoadU(d, gamma + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = ((x[i] - mean) * inv_std) * gamma[i];
    } else if (beta) {
        for (; i + N <= n; i += N) {
            const auto norm = hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv);
            hn::StoreU(hn::Add(norm, hn::LoadU(d, beta + i)), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std + beta[i];
    } else {
        for (; i + N <= n; i += N) {
            hn::StoreU(hn::Mul(hn::Sub(hn::LoadU(d, x + i), vmean), vinv), d, y + i);
        }
        for (; i < n; ++i) y[i] = (x[i] - mean) * inv_std;
    }
}

static inline void Gemv4RowsF32(const float* HWY_RESTRICT a0, const float* HWY_RESTRICT a1,
                                const float* HWY_RESTRICT a2, const float* HWY_RESTRICT a3,
                                const float* HWY_RESTRICT x, size_t K,
                                float alpha, float beta, float* y0) {
    const hn::ScalableTag<float> d;
    const size_t N = hn::Lanes(d);
    auto acc0 = hn::Zero(d);
    auto acc1 = hn::Zero(d);
    auto acc2 = hn::Zero(d);
    auto acc3 = hn::Zero(d);
    size_t k = 0;
    for (; k + N <= K; k += N) {
        const auto vx = hn::LoadU(d, x + k);
        acc0 = hn::MulAdd(hn::LoadU(d, a0 + k), vx, acc0);
        acc1 = hn::MulAdd(hn::LoadU(d, a1 + k), vx, acc1);
        acc2 = hn::MulAdd(hn::LoadU(d, a2 + k), vx, acc2);
        acc3 = hn::MulAdd(hn::LoadU(d, a3 + k), vx, acc3);
    }
    float s0 = hn::ReduceSum(d, acc0);
    float s1 = hn::ReduceSum(d, acc1);
    float s2 = hn::ReduceSum(d, acc2);
    float s3 = hn::ReduceSum(d, acc3);
    for (; k < K; ++k) {
        const float xv = x[k];
        s0 += a0[k] * xv;
        s1 += a1[k] * xv;
        s2 += a2[k] * xv;
        s3 += a3[k] * xv;
    }
    if (beta == 0.0f) {
        y0[0] = alpha * s0;
        y0[1] = alpha * s1;
        y0[2] = alpha * s2;
        y0[3] = alpha * s3;
    } else {
        y0[0] = alpha * s0 + beta * y0[0];
        y0[1] = alpha * s1 + beta * y0[1];
        y0[2] = alpha * s2 + beta * y0[2];
        y0[3] = alpha * s3 + beta * y0[3];
    }
}

void GemvF32(size_t M, size_t K, float alpha, const float* A, size_t lda,
             const float* x, float beta, float* y) {
    const int cfg_max_t = nvxk::get_runtime_config().max_threads;
    const size_t m4 = M / 4;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::min(omp_get_max_threads(), phys_cores);
    const int nth = (cfg_max_t > 1) ? cfg_max_t : std::max(1, auto_t);
    const std::ptrdiff_t m4_signed = static_cast<std::ptrdiff_t>(m4);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t b = 0; b < m4_signed; ++b) {
        const size_t i = static_cast<size_t>(b) * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#else
    (void)cfg_max_t;
    for (size_t b = 0; b < m4; ++b) {
        const size_t i = b * 4;
        Gemv4RowsF32(A + i * lda, A + (i + 1) * lda, A + (i + 2) * lda, A + (i + 3) * lda,
                     x, K, alpha, beta, y + i);
    }
#endif
    for (size_t i = m4 * 4; i < M; ++i) {
        const float dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0f) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
}

void GemvF64(size_t M, size_t K, double alpha, const double* A, size_t lda,
             const double* x, double beta, double* y) {
    const int cfg_max_t = nvxk::get_runtime_config().max_threads;
#if defined(_OPENMP)
    const bool allow_omp = (cfg_max_t != 1);
    const bool use_omp = allow_omp && (M >= 64 &&
                          M <= static_cast<size_t>(std::numeric_limits<std::ptrdiff_t>::max()) &&
                          K > 0 && M >= 65536 / K);
    const int phys_cores = std::max(1, ::XK_get_active_profile().hw.physical_cores);
    const int auto_t = std::min(omp_get_max_threads(), phys_cores);
    const int nth = (cfg_max_t > 1) ? cfg_max_t : std::max(1, auto_t);
    const std::ptrdiff_t m_signed = static_cast<std::ptrdiff_t>(M);
#pragma omp parallel for schedule(static) num_threads(nth) if(use_omp)
    for (std::ptrdiff_t i_s = 0; i_s < m_signed; ++i_s) {
        const size_t i = static_cast<size_t>(i_s);
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#else
    (void)cfg_max_t;
    for (size_t i = 0; i < M; ++i) {
        const double dot_val = DotImpl(A + i * lda, x, K);
        y[i] = (beta == 0.0) ? (alpha * dot_val) : (alpha * dot_val + beta * y[i]);
    }
#endif
}

}  // namespace HWY_NAMESPACE
}  // namespace simd
}  // namespace nvxk
HWY_AFTER_NAMESPACE();

#endif  // NVXK_HIGHWAY_KERNELS_INL_H_
````

## File: src/cli/nvxk_cli.cpp
````cpp
#include <nvxk/unified.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct BenchRow {
    std::string category;
    std::string op_name;
    std::string dtype;
    std::string dims;
    std::string backend;
    int threads = 1;
    bool pinned = false;
    int warmup = 2;
    int iters = 5;
    double median_ms = 0.0;
    double gflops = 0.0;
    double gbs = 0.0;
};

double median_val(std::vector<double> v) {
    if (v.empty()) return 0.0;
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    return (n % 2 == 1) ? v[n / 2] : 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

void print_usage() {
    std::cout
        << "NVXK Unified Computing Engine CLI v" << NVXK_UNIFIED_VERSION_STRING << "\n"
        << "Usage: nvxk_cli [options]\n"
        << "  --info                  Show unified engine, CPU, ISA, topology & backend status\n"
        << "  --topology              Show detailed hwloc / fallback CPU, cache & NUMA topology\n"
        << "  --simd                  Show Google Highway runtime SIMD dispatch & lane widths\n"
        << "  --backends              Show available computational backends & dispatch policy\n"
        << "  --verify                Run cross-backend numerical equivalence suite\n"
        << "  --benchmark             Run authentic GEMM + Vector/AI SIMD + Pinning benchmark suite\n"
        << "  --backend=<name>        Override GEMM backend (auto|native|blis|scalar)\n"
        << "  --vec-backend=<name>    Override vector backend (auto|highway|scalar)\n"
        << "  --threads=<N>           Set max thread count (0=auto)\n"
        << "  --no-pin                Disable hwloc thread pinning\n"
        << "  --trace                 Enable dispatch decision trace logging\n"
        << "  --csv=<file>            Export benchmark results to CSV\n"
        << "  --json=<file>           Export benchmark results to JSON\n"
        << "  --help                  Show this message\n";
}

void print_info() {
    const XK_HardwareInfo hw = XK_detect_hardware();
    const auto& topo = nvxk::topology::cached_topology();
    const auto simd = nvxk::simd::query_info();
    const auto blis = nvxk::blas::query_info();

    std::cout << "=== NVXK UNIFIED COMPUTING ENGINE v" << NVXK_UNIFIED_VERSION_STRING << " ===\n";
    std::cout << "Core Version     : " << XK_version_string() << " (Unified v" << NVXK_UNIFIED_VERSION_STRING << ")\n";
    std::cout << "CPU              : " << hw.brand << " (" << hw.vendor << ")\n";
    std::cout << "ISA Flags        : AVX2=" << (hw.has_avx2 ? "yes" : "no")
              << " FMA=" << (hw.has_fma ? "yes" : "no")
              << " AVX512F=" << (hw.has_avx512f ? "yes" : "no")
              << " NEON=" << (hw.has_neon ? "yes" : "no")
              << " ASM6x16=" << (XK_has_avx2_asm_kernel() ? "yes" : "no") << "\n";
    std::cout << nvxk::topology::format_summary(topo);
    std::cout << "SIMD Subsystem   : " << simd.backend_name
              << " | ActiveTarget=" << simd.active_target
              << " (f32_lanes=" << simd.lanes_f32 << ", f64_lanes=" << simd.lanes_f64 << ")\n";
    std::cout << "Matrix Subsystem : BLIS compiled=" << (blis.compiled_in ? "yes" : "no")
              << " | " << blis.version << "\n";
}

void print_simd() {
    const auto simd = nvxk::simd::query_info();
    std::cout << "=== NVXK SIMD SUBSYSTEM ===\n";
    std::cout << "Backend          : " << simd.backend_name << "\n";
    std::cout << "Active Target    : " << simd.active_target << "\n";
    std::cout << "Lanes (f32/f64)  : " << simd.lanes_f32 << " / " << simd.lanes_f64 << "\n";
    std::cout << "Supported Targets: ";
    for (size_t i = 0; i < simd.supported_targets.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << simd.supported_targets[i];
    }
    std::cout << "\n";
}

void print_backends() {
    const auto cfg = nvxk::get_runtime_config();
    const auto simd = nvxk::simd::query_info();
    const auto blis = nvxk::blas::query_info();
    const auto& topo = nvxk::topology::cached_topology();
    std::cout << "=== NVXK BACKEND ORCHESTRATION ===\n";
    std::cout << "Active GEMM Policy   : " << nvxk::backend_kind_name(cfg.gemm_backend) << "\n";
    std::cout << "Active Vector Policy : " << nvxk::backend_kind_name(cfg.vector_backend) << "\n";
    std::cout << "Thread Pinning       : " << (cfg.enable_hwloc_affinity ? "enabled" : "disabled") << "\n";
    std::cout << "Subsystems Status:\n";
    std::cout << "  - NVXK Core & Scalar Reference : ALWAYS AVAILABLE\n";
    std::cout << "  - NVXK Native AVX2+FMA / ASM   : " << (XK_has_avx2_fma() ? "AVAILABLE" : "UNAVAILABLE") << "\n";
    std::cout << "  - Google Highway SIMD          : " << (simd.highway_active ? ("AVAILABLE (" + simd.active_target + ")") : "FALLBACK") << "\n";
    std::cout << "  - BLIS Matrix Backend          : " << (blis.available ? ("AVAILABLE (" + blis.version + ")") : "UNAVAILABLE (native fallback)") << "\n";
    std::cout << "  - hwloc Hardware Topology      : " << (topo.hwloc_active ? ("AVAILABLE (" + topo.backend_name + ")") : "NATIVE FALLBACK") << "\n";
}

int run_verify() {
    const size_t M = 97, K = 83, N = 71;
    std::vector<float> A(M * K), B(K * N), C_ref(M * N, 0.0f), C_opt(M * N, 0.0f);
    for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<float>(static_cast<int>((i * 17) % 29) - 14) * 0.07f;
    for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<float>(static_cast<int>((i * 13) % 23) - 11) * 0.09f;

    nvxk::RuntimeConfig scalar_cfg = nvxk::get_runtime_config();
    scalar_cfg.gemm_backend = nvxk::BackendKind::Scalar;
    nvxk::dispatch::gemm(A.data(), B.data(), C_ref.data(), M, K, N, &scalar_cfg);
    auto dec = nvxk::dispatch::gemm(A.data(), B.data(), C_opt.data(), M, K, N);

    double max_abs = 0.0, max_rel = 0.0;
    for (size_t i = 0; i < C_ref.size(); ++i) {
        const double diff = std::abs(static_cast<double>(C_opt[i]) - static_cast<double>(C_ref[i]));
        const double denom = std::max(1.0, std::abs(static_cast<double>(C_ref[i])));
        max_abs = std::max(max_abs, diff);
        max_rel = std::max(max_rel, diff / denom);
    }

    const size_t vn = 4099;
    std::vector<float> vx(vn), vy(vn), out_hwy(vn), out_ref(vn);
    for (size_t i = 0; i < vn; ++i) {
        vx[i] = static_cast<float>(static_cast<int>(i % 37) - 18) * 0.13f;
        vy[i] = static_cast<float>(static_cast<int>(i % 41) - 20) * 0.11f;
    }

    nvxk::simd::gelu_approx(vx.data(), out_ref.data(), vn, nvxk::BackendKind::Scalar);
    nvxk::simd::gelu_approx(vx.data(), out_hwy.data(), vn, nvxk::BackendKind::Highway);
    double gelu_err = 0.0;
    for (size_t i = 0; i < vn; ++i) gelu_err = std::max(gelu_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    nvxk::simd::softmax(vx.data(), out_ref.data(), vn, nvxk::BackendKind::Scalar);
    nvxk::simd::softmax(vx.data(), out_hwy.data(), vn, nvxk::BackendKind::Highway);
    double sm_err = 0.0;
    for (size_t i = 0; i < vn; ++i) sm_err = std::max(sm_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    nvxk::simd::layernorm(vx.data(), out_ref.data(), vn, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Scalar);
    nvxk::simd::layernorm(vx.data(), out_hwy.data(), vn, 1e-5f, nullptr, nullptr, nvxk::BackendKind::Highway);
    double ln_err = 0.0;
    for (size_t i = 0; i < vn; ++i) ln_err = std::max(ln_err, std::abs(double(out_hwy[i]) - double(out_ref[i])));

    const float d_ref = nvxk::simd::dot(vx.data(), vy.data(), vn, nvxk::BackendKind::Scalar);
    const float d_hwy = nvxk::simd::dot(vx.data(), vy.data(), vn, nvxk::BackendKind::Highway);
    const double dot_rel = std::abs(double(d_hwy) - double(d_ref)) / std::max(1.0, std::abs(double(d_ref)));

    std::cout << "=== NVXK v5 CROSS-BACKEND VERIFICATION ===\n";
    std::cout << "GEMM (97x83x71 f32, backend=" << nvxk::backend_kind_name(dec.selected_backend)
              << ", threads=" << dec.threads << "): max_rel=" << max_rel << (max_rel < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "Dot (4099 f32, Highway vs Scalar)       : rel_err=" << dot_rel << (dot_rel < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "GELU (4099 f32, Highway vs Scalar)      : max_abs=" << gelu_err << (gelu_err < 1e-5 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "Softmax (4099 f32, Highway vs Scalar)   : max_abs=" << sm_err << (sm_err < 1e-6 ? " [PASS]" : " [FAIL]") << "\n";
    std::cout << "LayerNorm (4099 f32, Highway vs Scalar) : max_abs=" << ln_err << (ln_err < 1e-4 ? " [PASS]" : " [FAIL]") << "\n";

    return (max_rel < 1e-4 && dot_rel < 1e-4 && gelu_err < 1e-5 && sm_err < 1e-6 && ln_err < 1e-4) ? 0 : 1;
}

std::vector<BenchRow> run_benchmarks() {
    std::vector<BenchRow> rows;
    const auto cfg = nvxk::get_runtime_config();
    const auto& topo = nvxk::topology::cached_topology();
    const auto simd_info = nvxk::simd::query_info();

    std::cout << "=== NVXK v5 UNIFIED BENCHMARK SUITE ===\n";
    std::cout << "Methodology: median of timed iterations after warm-up; verified vs scalar reference.\n\n";

    // 1. Vector & Transcendental / AI Activation Benchmarks (Highway AVX3_SPR vs Scalar)
    const size_t vec_n = 1 << 20;  // 1,048,576 floats
    std::vector<float> va(vec_n), vb(vec_n), vc(vec_n, 0.0f);
    for (size_t i = 0; i < vec_n; ++i) {
        va[i] = static_cast<float>(static_cast<int>(i % 200) - 100) * 0.03f;
        vb[i] = static_cast<float>(static_cast<int>((i * 7) % 200) - 100) * 0.02f;
    }

    auto bench_vec = [&](const std::string& op, int flops_per_elem, int bytes_per_elem, auto fn) {
        for (nvxk::BackendKind bk : {nvxk::BackendKind::Scalar, nvxk::BackendKind::Highway}) {
            const int warmup = 2, iters = 11;
            for (int w = 0; w < warmup; ++w) fn(bk);
            std::vector<double> times;
            for (int it = 0; it < iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                fn(bk);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow r;
            r.category = "Vector";
            r.op_name = op;
            r.dtype = "f32";
            r.dims = std::to_string(vec_n);
            r.backend = (bk == nvxk::BackendKind::Highway && simd_info.highway_active)
                            ? ("highway:" + simd_info.active_target)
                            : "scalar";
            r.threads = 1; r.warmup = warmup; r.iters = iters;
            r.median_ms = median_val(times);
            r.gflops = (static_cast<double>(flops_per_elem) * vec_n / (r.median_ms * 1e-3)) / 1e9;
            r.gbs = (static_cast<double>(bytes_per_elem) * vec_n / (r.median_ms * 1e-3)) / 1e9;
            rows.push_back(r);
        }
    };

    volatile float sink = 0.0f;
    bench_vec("vec_add", 1, 12, [&](nvxk::BackendKind bk) { nvxk::simd::vec_add(va.data(), vb.data(), vc.data(), vec_n, bk); });
    bench_vec("dot", 2, 8, [&](nvxk::BackendKind bk) { sink = nvxk::simd::dot(va.data(), vb.data(), vec_n, bk); });
    bench_vec("gelu", 10, 8, [&](nvxk::BackendKind bk) { nvxk::simd::gelu_approx(va.data(), vc.data(), vec_n, bk); });
    bench_vec("softmax", 5, 8, [&](nvxk::BackendKind bk) { nvxk::simd::softmax(va.data(), vc.data(), vec_n, bk); });
    bench_vec("layernorm", 5, 8, [&](nvxk::BackendKind bk) { nvxk::simd::layernorm(va.data(), vc.data(), vec_n, 1e-5f, nullptr, nullptr, bk); });
    (void)sink;

    // 2. GEMV 1024x1024 (Scalar vs Highway+OMP)
    {
        const size_t M = 1024, K = 1024;
        std::vector<float> A(M * K, 0.5f), x(K, 0.25f), y(M, 0.0f);
        for (nvxk::BackendKind bk : {nvxk::BackendKind::Scalar, nvxk::BackendKind::Highway}) {
            const int warmup = 2, iters = 11;
            for (int w = 0; w < warmup; ++w) nvxk::simd::gemv(M, K, 1.0f, A.data(), K, x.data(), 0.0f, y.data(), bk);
            std::vector<double> times;
            for (int it = 0; it < iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                nvxk::simd::gemv(M, K, 1.0f, A.data(), K, x.data(), 0.0f, y.data(), bk);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow r;
            r.category = "BLAS2";
            r.op_name = "gemv";
            r.dtype = "f32";
            r.dims = "1024x1024";
            r.backend = (bk == nvxk::BackendKind::Highway && simd_info.highway_active)
                            ? ("highway:" + simd_info.active_target)
                            : "scalar";
            r.threads = (bk == nvxk::BackendKind::Highway) ? topo.physical_cores : 1;
            r.warmup = warmup; r.iters = iters;
            r.median_ms = median_val(times);
            r.gflops = (2.0 * M * K / (r.median_ms * 1e-3)) / 1e9;
            r.gbs = ((M * K + K + M) * sizeof(float) / (r.median_ms * 1e-3)) / 1e9;
            rows.push_back(r);
        }
    }

    // 3. GEMM (f32 & f64; 1T vs 2T; pinned vs unpinned)
    XK_Workspace ws(64 * 1024 * 1024);
    struct GemmCase { size_t M, K, N; int iters; };
    const std::vector<GemmCase> cases = {
        {64, 64, 64, 15},
        {256, 256, 256, 9},
        {512, 512, 512, 7},
        {4, 1024, 1024, 15}
    };
    for (const auto& c : cases) {
        std::vector<float> A(c.M * c.K, 0.5f), B(c.K * c.N, 0.25f), C(c.M * c.N, 0.0f);
        std::vector<int> tlist = {1};
        if (topo.physical_cores > 1) tlist.push_back(topo.physical_cores);
        for (int tc : tlist) {
            nvxk::RuntimeConfig run_cfg = cfg;
            run_cfg.max_threads = tc;
            const int warmup = 2;
            nvxk::dispatch::DispatchDecision dec;
            for (int w = 0; w < warmup; ++w) dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), c.M, c.K, c.N, &run_cfg, &ws);
            std::vector<double> times;
            for (int it = 0; it < c.iters; ++it) {
                auto t0 = std::chrono::steady_clock::now();
                dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), c.M, c.K, c.N, &run_cfg, &ws);
                auto t1 = std::chrono::steady_clock::now();
                times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
            }
            BenchRow rg;
            rg.category = "GEMM";
            rg.op_name = "sgemm";
            rg.dtype = "f32";
            rg.dims = std::to_string(c.M) + "x" + std::to_string(c.K) + "x" + std::to_string(c.N);
            rg.backend = nvxk::backend_kind_name(dec.selected_backend);
            rg.threads = dec.threads;
            rg.pinned = dec.pin_threads;
            rg.warmup = warmup; rg.iters = c.iters;
            rg.median_ms = median_val(times);
            rg.gflops = (2.0 * double(c.M) * double(c.K) * double(c.N) / (rg.median_ms * 1e-3)) / 1e9;
            rows.push_back(rg);
        }
    }

    // f64 DGEMM 256x256x256
    {
        const size_t N = 256;
        std::vector<double> A(N * N, 0.5), B(N * N, 0.25), C(N * N, 0.0);
        nvxk::RuntimeConfig run_cfg = cfg;
        run_cfg.max_threads = topo.physical_cores;
        nvxk::dispatch::DispatchDecision dec;
        for (int w = 0; w < 2; ++w) dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), N, N, N, &run_cfg, &ws);
        std::vector<double> times;
        for (int it = 0; it < 7; ++it) {
            auto t0 = std::chrono::steady_clock::now();
            dec = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), N, N, N, &run_cfg, &ws);
            auto t1 = std::chrono::steady_clock::now();
            times.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        BenchRow rd;
        rd.category = "GEMM"; rd.op_name = "dgemm"; rd.dtype = "f64"; rd.dims = "256x256x256";
        rd.backend = nvxk::backend_kind_name(dec.selected_backend);
        rd.threads = dec.threads; rd.pinned = dec.pin_threads; rd.warmup = 2; rd.iters = 7;
        rd.median_ms = median_val(times);
        rd.gflops = (2.0 * double(N) * double(N) * double(N) / (rd.median_ms * 1e-3)) / 1e9;
        rows.push_back(rd);
    }

    std::cout << std::left
              << std::setw(8) << "Cat"
              << std::setw(11) << "Op"
              << std::setw(14) << "Dims"
              << std::setw(21) << "Backend"
              << std::right
              << std::setw(4) << "Thr"
              << std::setw(5) << "Pin"
              << std::setw(10) << "Med(ms)"
              << std::setw(10) << "GFLOPS"
              << std::setw(10) << "GB/s" << "\n";
    std::cout << std::string(93, '-') << "\n";
    std::cout << std::fixed << std::setprecision(3);
    for (const auto& r : rows) {
        std::cout << std::left
                  << std::setw(8) << r.category
                  << std::setw(11) << r.op_name
                  << std::setw(14) << r.dims
                  << std::setw(21) << r.backend
                  << std::right
                  << std::setw(4) << r.threads
                  << std::setw(5) << (r.pinned ? "yes" : "no")
                  << std::setw(10) << r.median_ms
                  << std::setw(10) << r.gflops
                  << std::setw(10) << r.gbs << "\n";
    }
    return rows;
}

void export_csv(const std::string& path, const std::vector<BenchRow>& rows) {
    std::ofstream ofs(path);
    ofs << "category,op,dtype,dims,backend,threads,pinned,warmup,iters,median_ms,gflops,gbs\n";
    for (const auto& r : rows) {
        ofs << r.category << "," << r.op_name << "," << r.dtype << "," << r.dims << ","
            << r.backend << "," << r.threads << "," << (r.pinned ? 1 : 0) << ","
            << r.warmup << "," << r.iters << "," << r.median_ms << "," << r.gflops << "," << r.gbs << "\n";
    }
}

void export_json(const std::string& path, const std::vector<BenchRow>& rows) {
    std::ofstream ofs(path);
    ofs << "{\n  \"engine\": \"NVXK Unified Computing Engine\",\n  \"version\": \""
        << NVXK_UNIFIED_VERSION_STRING << "\",\n  \"results\": [\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        ofs << "    {\"category\":\"" << r.category << "\",\"op\":\"" << r.op_name
            << "\",\"dtype\":\"" << r.dtype << "\",\"dims\":\"" << r.dims
            << "\",\"backend\":\"" << r.backend << "\",\"threads\":" << r.threads
            << ",\"pinned\":" << (r.pinned ? "true" : "false")
            << ",\"median_ms\":" << r.median_ms << ",\"gflops\":" << r.gflops
            << ",\"gbs\":" << r.gbs << "}" << (i + 1 < rows.size() ? "," : "") << "\n";
    }
    ofs << "  ]\n}\n";
}

}  // namespace

int main(int argc, char** argv) {
    nvxk::apply_env_overrides();
    nvxk::RuntimeConfig cfg = nvxk::get_runtime_config();

    bool do_info = false, do_topo = false, do_simd = false, do_backends = false;
    bool do_verify = false, do_bench = false;
    std::string csv_path, json_path;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") { print_usage(); return 0; }
        else if (arg == "--info") do_info = true;
        else if (arg == "--topology") do_topo = true;
        else if (arg == "--simd") do_simd = true;
        else if (arg == "--backends") do_backends = true;
        else if (arg == "--verify") do_verify = true;
        else if (arg == "--benchmark") do_bench = true;
        else if (arg == "--no-pin") cfg.enable_hwloc_affinity = false;
        else if (arg == "--trace") cfg.enable_trace = true;
        else if (arg.rfind("--backend=", 0) == 0) cfg.gemm_backend = nvxk::parse_backend_kind(arg.substr(10));
        else if (arg.rfind("--vec-backend=", 0) == 0) cfg.vector_backend = nvxk::parse_backend_kind(arg.substr(14));
        else if (arg.rfind("--threads=", 0) == 0) cfg.max_threads = std::atoi(arg.substr(10).c_str());
        else if (arg.rfind("--csv=", 0) == 0) csv_path = arg.substr(6);
        else if (arg.rfind("--json=", 0) == 0) json_path = arg.substr(7);
        else {
            std::cerr << "Unknown option: " << arg << "\n";
            print_usage();
            return 2;
        }
    }

    nvxk::set_runtime_config(cfg);

    if (!do_info && !do_topo && !do_simd && !do_backends && !do_verify && !do_bench) {
        do_info = true;
    }

    if (do_info) print_info();
    if (do_topo) std::cout << nvxk::topology::format_summary(nvxk::topology::cached_topology());
    if (do_simd) print_simd();
    if (do_backends) print_backends();
    int rc = 0;
    if (do_verify) rc |= run_verify();
    if (do_bench) {
        auto rows = run_benchmarks();
        if (!csv_path.empty()) export_csv(csv_path, rows);
        if (!json_path.empty()) export_json(json_path, rows);
    }
    return rc;
}
````

## File: src/core/nvxk_config.cpp
````cpp
#include <nvxk/config.hpp>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <mutex>

namespace nvxk {

namespace {

std::mutex& config_mutex() {
    static std::mutex m;
    return m;
}

RuntimeConfig& config_storage() {
    static RuntimeConfig cfg;
    return cfg;
}

std::string to_lower_ascii(std::string s) {
    for (char& ch : s) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return s;
}

}  // namespace

const char* backend_kind_name(BackendKind kind) noexcept {
    switch (kind) {
        case BackendKind::Auto:       return "auto";
        case BackendKind::Scalar:     return "scalar";
        case BackendKind::NvxkNative: return "nvxk-native";
        case BackendKind::Highway:    return "highway";
        case BackendKind::Blis:       return "blis";
        default:                      return "unknown";
    }
}

BackendKind parse_backend_kind(const std::string& name) noexcept {
    const std::string low = to_lower_ascii(name);
    if (low == "auto" || low.empty()) return BackendKind::Auto;
    if (low == "scalar" || low == "ref" || low == "reference") return BackendKind::Scalar;
    if (low == "native" || low == "nvxk" || low == "nvxk-native" || low == "avx2") {
        return BackendKind::NvxkNative;
    }
    if (low == "highway" || low == "hwy" || low == "simd") return BackendKind::Highway;
    if (low == "blis") return BackendKind::Blis;
    return BackendKind::Auto;
}

RuntimeConfig get_runtime_config() {
    std::lock_guard<std::mutex> lock(config_mutex());
    return config_storage();
}

void set_runtime_config(const RuntimeConfig& cfg) {
    std::lock_guard<std::mutex> lock(config_mutex());
    config_storage() = cfg;
}

void apply_env_overrides() {
    std::lock_guard<std::mutex> lock(config_mutex());
    RuntimeConfig& cfg = config_storage();

    if (const char* v = std::getenv("NVXK_BACKEND")) {
        cfg.gemm_backend = parse_backend_kind(v);
    }
    if (const char* v = std::getenv("NVXK_VEC_BACKEND")) {
        cfg.vector_backend = parse_backend_kind(v);
    }
    if (const char* v = std::getenv("NVXK_THREADS")) {
        const int t = std::atoi(v);
        if (t >= 0) cfg.max_threads = t;
    }
    if (const char* v = std::getenv("NVXK_AFFINITY")) {
        const std::string low = to_lower_ascii(v);
        cfg.enable_hwloc_affinity = !(low == "0" || low == "off" || low == "false");
    }
    if (const char* v = std::getenv("NVXK_TRACE")) {
        const std::string low = to_lower_ascii(v);
        cfg.enable_trace = (low == "1" || low == "on" || low == "true");
    }
}

}  // namespace nvxk
````

## File: src/core/nvxk_dispatcher.cpp
````cpp
#include <nvxk/dispatcher.hpp>
#include <nvxk/blas_backend.hpp>
#include <nvxk/simd.hpp>
#include <nvxk/topology.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <sstream>
#include <vector>

namespace nvxk {
namespace dispatch {

namespace {

int resolve_thread_budget(const RuntimeConfig& cfg, int planned_threads) {
    const auto& topo = topology::cached_topology();
    int t = (cfg.max_threads > 0) ? cfg.max_threads : planned_threads;
    t = std::max(1, t);
    if (topo.logical_pus > 0) {
        t = std::min(t, topo.logical_pus);
    }
    return t;
}

void maybe_pin_team_once(int threads, bool pin_enabled) {
    if (!pin_enabled || threads <= 1) return;
    static std::atomic<int> last_pinned_threads{0};
    if (last_pinned_threads.load(std::memory_order_relaxed) != threads) {
        if (topology::pin_openmp_team(threads) > 0) {
            last_pinned_threads.store(threads, std::memory_order_relaxed);
        }
    }
}

void log_trace(const DispatchDecision& dec, size_t M, size_t N, size_t K, size_t eb) {
    std::fprintf(stderr,
                 "[NVXK::Dispatch] GEMM(%zux%zux%zu, %zuB) -> backend=%s threads=%d pin=%d fallback=%d | %s\n",
                 M, N, K, eb, backend_kind_name(dec.selected_backend),
                 dec.threads, dec.pin_threads ? 1 : 0, dec.fallback_occurred ? 1 : 0,
                 dec.reason.c_str());
}

}  // namespace

double calibrate_blis_crossover() {
    RuntimeConfig cfg = get_runtime_config();
    const auto blis_info = blas::query_info();
    if (!blis_info.available) {
        return cfg.blis_gemm_flops_threshold;
    }

    const size_t sizes[4] = {64, 128, 256, 512};
    const int threads = std::max(1, topology::cached_topology().physical_cores);
    double crossover = 1e18;  // stay NVXK native unless BLIS wins
    XK_Workspace ws(32 * 1024 * 1024);

    for (size_t n : sizes) {
        std::vector<float> A(n * n, 0.5f), B(n * n, 0.25f), C(n * n, 0.0f);
        XK_WorkloadDesc wd(n, n, n, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = threads;

        // Warm-up
        XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                     n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, &wd, &ws);
        blas::blis_gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                            n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, threads);

        auto t0 = std::chrono::steady_clock::now();
        for (int it = 0; it < 3; ++it) {
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, &wd, &ws);
        }
        auto t1 = std::chrono::steady_clock::now();
        for (int it = 0; it < 3; ++it) {
            blas::blis_gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                                n, n, n, 1.0f, A.data(), n, B.data(), n, 0.0f, C.data(), n, threads);
        }
        auto t2 = std::chrono::steady_clock::now();

        const double native_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const double blis_ms = std::chrono::duration<double, std::milli>(t2 - t1).count();
        if (blis_ms < native_ms * 0.95) {
            crossover = 2.0 * static_cast<double>(n) * static_cast<double>(n) * static_cast<double>(n);
            break;
        }
    }

    cfg.blis_gemm_flops_threshold = crossover;
    cfg.blis_crossover_calibrated = true;
    set_runtime_config(cfg);
    return crossover;
}

DispatchDecision select_gemm_backend(size_t M, size_t N, size_t K,
                                     size_t elem_bytes,
                                     const RuntimeConfig* override_cfg) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec;
    dec.flops = 2.0 * static_cast<double>(M) * static_cast<double>(N) * static_cast<double>(K);

    XK_WorkloadDesc wd(M, K, N, elem_bytes);
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (cfg.max_threads > 0) {
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = cfg.max_threads;
    }
    const XK_HardwareProfile prof = XK_get_active_profile();
    dec.native_plan = XK_plan_gemm(wd, prof);
    dec.threads = resolve_thread_budget(cfg, dec.native_plan.threads);

    const auto& topo = topology::cached_topology();
    dec.pin_threads = cfg.enable_hwloc_affinity && topo.affinity_supported && dec.threads > 1;

    const auto blis_info = blas::query_info();
    const bool has_native_avx2 = prof.hw.has_avx2 && prof.hw.has_fma && XK_has_avx2_fma();

    if (cfg.gemm_backend == BackendKind::Scalar) {
        dec.selected_backend = BackendKind::Scalar;
        dec.reason = "Explicitly forced to Scalar reference backend via RuntimeConfig/NVXK_BACKEND";
        return dec;
    }
    if (cfg.gemm_backend == BackendKind::Blis) {
        if (blis_info.available) {
            dec.selected_backend = BackendKind::Blis;
            dec.reason = "Explicitly requested BLIS backend (available: " + blis_info.version + ")";
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = has_native_avx2 ? BackendKind::NvxkNative : BackendKind::Scalar;
        dec.reason = "Requested BLIS backend unavailable; safely falling back to " +
                     std::string(backend_kind_name(dec.selected_backend));
        return dec;
    }
    if (cfg.gemm_backend == BackendKind::NvxkNative) {
        dec.selected_backend = has_native_avx2 ? BackendKind::NvxkNative : BackendKind::Scalar;
        dec.fallback_occurred = !has_native_avx2;
        dec.reason = has_native_avx2
                         ? "Explicitly requested NVXK native AVX2/BLIS-style kernel"
                         : "NVXK native AVX2 unavailable on host CPU; safely falling back to Scalar";
        return dec;
    }

    if (M == 0 || N == 0 || K == 0 || dec.flops < cfg.small_gemm_flops_threshold) {
        dec.selected_backend = BackendKind::Scalar;
        dec.threads = 1;
        dec.pin_threads = false;
        dec.reason = "Tiny workload (< small_gemm_flops_threshold); Scalar avoids packing/dispatch overhead";
        return dec;
    }

    if (has_native_avx2 && elem_bytes == sizeof(float) && M <= 4 && N >= 16 && K >= 8) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Thin-M workload (M<=4); routing to NVXK native AVX2 Thin-M kernel";
        return dec;
    }

    if (has_native_avx2 && elem_bytes == sizeof(float) && N <= 4 && M >= 16 && K >= 8) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Thin-N workload (N<=4); routing to NVXK native AVX2 Thin-N kernel";
        return dec;
    }

    if (blis_info.available && dec.flops >= cfg.blis_gemm_flops_threshold) {
        dec.selected_backend = BackendKind::Blis;
        dec.reason = "Large GEMM (>= blis_gemm_flops_threshold) with BLIS linked; routing to BLIS";
        return dec;
    }

    if (has_native_avx2) {
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason = "Routing to NVXK native AVX2+FMA 6x16/6x8 kernel (" + dec.native_plan.explanation.reason + ")";
        return dec;
    }

    dec.selected_backend = BackendKind::Scalar;
    dec.reason = "No AVX2+FMA or BLIS available; routing to portable Scalar reference kernel";
    return dec;
}

DispatchDecision select_vector_backend(size_t n, const RuntimeConfig* override_cfg) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec;
    dec.threads = 1;
    dec.flops = static_cast<double>(n);
    const auto simd_info = simd::query_info();

    if (cfg.vector_backend == BackendKind::Scalar) {
        dec.selected_backend = BackendKind::Scalar;
        dec.reason = "Explicitly forced Scalar vector backend";
        return dec;
    }
    if (simd_info.highway_active &&
        (cfg.vector_backend == BackendKind::Highway || n >= cfg.highway_min_elems_threshold)) {
        dec.selected_backend = BackendKind::Highway;
        dec.reason = "Google Highway dynamic dispatch (" + simd_info.active_target + ")";
        return dec;
    }
    dec.selected_backend = BackendKind::Scalar;
    dec.fallback_occurred = (cfg.vector_backend == BackendKind::Highway && !simd_info.highway_active);
    dec.reason = simd_info.highway_active
                     ? "Short vector (< highway_min_elems_threshold); Scalar avoids dispatch overhead"
                     : "Highway not enabled; Scalar reference fallback";
    return dec;
}

DispatchDecision gemm_f32(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          const RuntimeConfig* override_cfg,
                          XK_Workspace* workspace) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec = select_gemm_backend(M, N, K, sizeof(float), &cfg);
    maybe_pin_team_once(dec.threads, dec.pin_threads);

    if (dec.selected_backend == BackendKind::Blis) {
        const bool ok = blas::blis_gemm_f32(layout, trans_a, trans_b, M, N, K,
                                            alpha, A, lda, B, ldb, beta, C, ldc,
                                            dec.threads);
        if (ok) {
            if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(float));
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason += " [BLIS runtime fallback -> NVXK Native]";
    }

    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (dec.selected_backend == BackendKind::Scalar) {
        XK_HardwareProfile sp = XK_get_active_profile();
        sp.hw.has_avx2 = false;
        sp.hw.has_fma = false;
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = dec.threads;
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, &sp, &dec.threads);
    } else {
        if (cfg.max_threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = dec.threads;
        }
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, nullptr, &dec.threads);
    }

    if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(float));
    return dec;
}

DispatchDecision gemm_f64(XK_Layout layout, XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          const RuntimeConfig* override_cfg,
                          XK_Workspace* workspace) {
    const RuntimeConfig cfg = override_cfg ? *override_cfg : get_runtime_config();
    DispatchDecision dec = select_gemm_backend(M, N, K, sizeof(double), &cfg);
    maybe_pin_team_once(dec.threads, dec.pin_threads);

    if (dec.selected_backend == BackendKind::Blis) {
        const bool ok = blas::blis_gemm_f64(layout, trans_a, trans_b, M, N, K,
                                            alpha, A, lda, B, ldb, beta, C, ldc,
                                            dec.threads);
        if (ok) {
            if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(double));
            return dec;
        }
        dec.fallback_occurred = true;
        dec.selected_backend = BackendKind::NvxkNative;
        dec.reason += " [BLIS runtime fallback -> NVXK Native]";
    }

    XK_WorkloadDesc wd(M, K, N, sizeof(double));
    wd.memory_budget_bytes = cfg.memory_budget_bytes;
    if (dec.selected_backend == BackendKind::Scalar) {
        XK_HardwareProfile sp = XK_get_active_profile();
        sp.hw.has_avx2 = false;
        sp.hw.has_fma = false;
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = dec.threads;
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, &sp, &dec.threads);
    } else {
        if (cfg.max_threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = dec.threads;
        }
        dec.native_plan = XK_gemm_blas(layout, trans_a, trans_b, M, N, K,
                                       alpha, A, lda, B, ldb, beta, C, ldc,
                                       &wd, workspace, nullptr, &dec.threads);
    }

    if (cfg.enable_trace) log_trace(dec, M, N, K, sizeof(double));
    return dec;
}

DispatchDecision gemm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg,
                      XK_Workspace* workspace) {
    return gemm_f32(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                    M, N, K, 1.0f, A, K, B, N, 0.0f, C, N, override_cfg, workspace);
}

DispatchDecision gemm(const double* A, const double* B, double* C,
                      size_t M, size_t K, size_t N,
                      const RuntimeConfig* override_cfg,
                      XK_Workspace* workspace) {
    return gemm_f64(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                    M, N, K, 1.0, A, K, B, N, 0.0, C, N, override_cfg, workspace);
}

}  // namespace dispatch
}  // namespace nvxk
````

## File: src/topology/nvxk_topology.cpp
````cpp
#include <nvxk/config.hpp>
#include <nvxk/topology.hpp>
#include <nvxk.h>

#include <algorithm>
#include <cstdlib>
#include <mutex>
#include <sstream>
#include <thread>
#include <unordered_set>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if defined(NVXK_ENABLE_HWLOC)
#include <hwloc.h>
#endif

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <malloc.h>
#elif defined(__linux__)
#include <pthread.h>
#include <sched.h>
#endif

namespace nvxk {
namespace topology {

namespace {

TopologyInfo discover_native_fallback() {
    TopologyInfo info;
    const XK_HardwareInfo hw = XK_detect_hardware();
    info.backend_name = "native-fallback";
    info.hwloc_compiled = (NVXK_HAS_HWLOC != 0);
    info.hwloc_active = false;
    info.packages = 1;
    info.physical_cores = std::max(1, hw.physical_cores);
    info.logical_pus = std::max(1, hw.logical_threads);
    info.numa_nodes = 1;
    info.l1d_bytes = hw.l1d_bytes;
    info.l2_bytes = hw.l2_bytes;
    info.l3_bytes = hw.l3_bytes;
    info.cache_line_bytes = 64;
    info.smt_ratio = static_cast<double>(info.logical_pus) /
                     static_cast<double>(info.physical_cores);
    info.numa_supported = false;
#if defined(__linux__) || defined(_WIN32)
    info.affinity_supported = true;
#else
    info.affinity_supported = false;
#endif
    for (int i = 0; i < info.physical_cores; ++i) {
        info.physical_core_os_ids.push_back(i);
    }

    CacheLevelInfo l1;
    l1.level = 1; l1.type = "Data"; l1.size_bytes = info.l1d_bytes; l1.line_size_bytes = 64;
    CacheLevelInfo l2;
    l2.level = 2; l2.type = "Unified"; l2.size_bytes = info.l2_bytes; l2.line_size_bytes = 64;
    CacheLevelInfo l3;
    l3.level = 3; l3.type = "Unified"; l3.size_bytes = info.l3_bytes; l3.line_size_bytes = 64;
    info.caches.push_back(l1);
    info.caches.push_back(l2);
    info.caches.push_back(l3);
    return info;
}

#if defined(NVXK_ENABLE_HWLOC)
struct CachedHwlocHandle {
    hwloc_topology_t topo = nullptr;
    bool valid = false;
    CachedHwlocHandle() {
        if (hwloc_topology_init(&topo) == 0) {
            if (hwloc_topology_load(topo) == 0) {
                valid = true;
            } else {
                hwloc_topology_destroy(topo);
                topo = nullptr;
            }
        }
    }
    ~CachedHwlocHandle() {
        if (topo) hwloc_topology_destroy(topo);
    }
};

static hwloc_topology_t get_cached_hwloc_handle() {
    static CachedHwlocHandle handle;
    return handle.valid ? handle.topo : nullptr;
}

bool discover_with_hwloc_raw(TopologyInfo& out) {
    hwloc_topology_t topo = get_cached_hwloc_handle();
    if (!topo) return false;

    out = TopologyInfo();
    out.hwloc_compiled = true;
    out.hwloc_active = true;
    out.backend_name = std::string("hwloc ") + HWLOC_VERSION;

    const int n_pkg = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_PACKAGE);
    const int n_core = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_CORE);
    const int n_pu = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_PU);
    const int n_numa = hwloc_get_nbobjs_by_type(topo, HWLOC_OBJ_NUMANODE);

    out.packages = (n_pkg > 0) ? n_pkg : 1;
    out.logical_pus = (n_pu > 0) ? n_pu : std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
    out.physical_cores = (n_core > 0) ? n_core : out.logical_pus;
    out.numa_nodes = (n_numa > 0) ? n_numa : 1;
    out.smt_ratio = static_cast<double>(out.logical_pus) /
                    static_cast<double>(std::max(1, out.physical_cores));

    const struct hwloc_topology_support* sup = hwloc_topology_get_support(topo);
    if (sup && sup->cpubind) {
        out.affinity_supported = (sup->cpubind->set_thisthread_cpubind != 0);
    }
    if (sup && sup->membind) {
        out.numa_supported = (out.numa_nodes > 1) && (sup->membind->alloc_membind != 0);
    }

    if (n_core > 0) {
        for (int i = 0; i < n_core; ++i) {
            hwloc_obj_t core = hwloc_get_obj_by_type(topo, HWLOC_OBJ_CORE, static_cast<unsigned>(i));
            if (core && core->cpuset) {
                const int first_pu = hwloc_bitmap_first(core->cpuset);
                if (first_pu >= 0) out.physical_core_os_ids.push_back(first_pu);
            }
        }
    }
    if (out.physical_core_os_ids.empty()) {
        for (int i = 0; i < n_pu; ++i) {
            hwloc_obj_t pu = hwloc_get_obj_by_type(topo, HWLOC_OBJ_PU, static_cast<unsigned>(i));
            if (pu) out.physical_core_os_ids.push_back(static_cast<int>(pu->os_index));
        }
    }

    const hwloc_obj_type_t cache_types[3] = {
        HWLOC_OBJ_L1CACHE, HWLOC_OBJ_L2CACHE, HWLOC_OBJ_L3CACHE
    };
    const int cache_levels[3] = {1, 2, 3};

    for (int ci = 0; ci < 3; ++ci) {
        const int n_c = hwloc_get_nbobjs_by_type(topo, cache_types[ci]);
        if (n_c > 0) {
            hwloc_obj_t cobj = hwloc_get_obj_by_type(topo, cache_types[ci], 0);
            if (cobj && cobj->attr && cobj->attr->cache.size > 0) {
                CacheLevelInfo cli;
                cli.level = cache_levels[ci];
                cli.size_bytes = static_cast<size_t>(cobj->attr->cache.size);
                cli.line_size_bytes = (cobj->attr->cache.linesize > 0)
                                          ? static_cast<size_t>(cobj->attr->cache.linesize)
                                          : 64;
                cli.associativity = cobj->attr->cache.associativity;
                cli.type = (cobj->attr->cache.type == HWLOC_OBJ_CACHE_DATA)
                               ? "Data"
                               : (cobj->attr->cache.type == HWLOC_OBJ_CACHE_INSTRUCTION
                                      ? "Instruction"
                                      : "Unified");
                if (cobj->cpuset) {
                    const int w = hwloc_bitmap_weight(cobj->cpuset);
                    cli.shared_by_pus = (w > 0) ? w : 1;
                }
                out.caches.push_back(cli);
                if (cli.line_size_bytes > 0) out.cache_line_bytes = cli.line_size_bytes;
                if (cache_levels[ci] == 1) out.l1d_bytes = cli.size_bytes;
                if (cache_levels[ci] == 2) out.l2_bytes = cli.size_bytes;
                if (cache_levels[ci] == 3) out.l3_bytes = cli.size_bytes;
            }
        }
    }

    return true;
}
#endif

}  // namespace

bool query_hwloc_overrides(int& physical_cores, int& logical_pus,
                           size_t& l1d_bytes, size_t& l2_bytes, size_t& l3_bytes) noexcept {
#if defined(NVXK_ENABLE_HWLOC)
    try {
        TopologyInfo raw;
        if (!discover_with_hwloc_raw(raw)) return false;
        if (raw.physical_cores > 0) physical_cores = raw.physical_cores;
        if (raw.logical_pus > 0) logical_pus = raw.logical_pus;
        if (raw.l1d_bytes >= 4096) l1d_bytes = raw.l1d_bytes;
        if (raw.l2_bytes >= 16384) l2_bytes = raw.l2_bytes;
        if (raw.l3_bytes >= 65536) l3_bytes = raw.l3_bytes;
        return true;
    } catch (...) {
        return false;
    }
#else
    (void)physical_cores; (void)logical_pus;
    (void)l1d_bytes; (void)l2_bytes; (void)l3_bytes;
    return false;
#endif
}

TopologyInfo discover() {
#if defined(NVXK_ENABLE_HWLOC)
    TopologyInfo hwloc_info;
    if (discover_with_hwloc_raw(hwloc_info)) {
        return hwloc_info;
    }
#endif
    return discover_native_fallback();
}

const TopologyInfo& cached_topology() {
    static TopologyInfo info = discover();
    return info;
}

#if defined(NVXK_ENABLE_HWLOC)
namespace {
// Reuse the single process-wide cached hwloc topology handle (no duplicate init/load).
hwloc_topology_t shared_hwloc_topology() {
    return get_cached_hwloc_handle();
}
}  // namespace
#endif

bool pin_current_thread_to_core(int core_index) noexcept {
    if (core_index < 0) return false;
    const TopologyInfo& info = cached_topology();
    if (!info.affinity_supported || info.physical_core_os_ids.empty()) {
        return false;
    }
    const int os_id = info.physical_core_os_ids[
        static_cast<size_t>(core_index) % info.physical_core_os_ids.size()];

#if defined(NVXK_ENABLE_HWLOC)
    hwloc_topology_t topo = shared_hwloc_topology();
    if (info.hwloc_active && topo) {
        hwloc_cpuset_t set = hwloc_bitmap_alloc();
        bool ok = false;
        if (set) {
            hwloc_bitmap_only(set, static_cast<unsigned>(os_id));
            ok = (hwloc_set_cpubind(topo, set, HWLOC_CPUBIND_THREAD) == 0);
            hwloc_bitmap_free(set);
        }
        if (ok) return true;
    }
#endif

#if defined(__linux__)
    if (os_id < 0 || os_id >= CPU_SETSIZE) return false;
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(os_id, &cpuset);
    return pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset) == 0;
#elif defined(_WIN32)
    if (os_id < 0 || os_id >= static_cast<int>(sizeof(DWORD_PTR) * 8)) return false;
    const DWORD_PTR mask = static_cast<DWORD_PTR>(1ULL << static_cast<unsigned>(os_id));
    return SetThreadAffinityMask(GetCurrentThread(), mask) != 0;
#else
    (void)os_id;
    return false;
#endif
}

int pin_openmp_team(int num_threads) noexcept {
#if defined(_OPENMP)
    if (num_threads <= 1) {
        return pin_current_thread_to_core(0) ? 1 : 0;
    }
    int pinned = 0;
#pragma omp parallel num_threads(num_threads) reduction(+:pinned)
    {
        const int tid = omp_get_thread_num();
        if (pin_current_thread_to_core(tid)) {
            pinned += 1;
        }
    }
    return pinned;
#else
    (void)num_threads;
    return pin_current_thread_to_core(0) ? 1 : 0;
#endif
}

#if defined(NVXK_ENABLE_HWLOC)
namespace {
std::mutex& hwloc_alloc_mutex() {
    static std::mutex m;
    return m;
}
std::unordered_set<void*>& hwloc_alloc_ptrs() {
    static std::unordered_set<void*> s;
    return s;
}
}  // namespace
#endif

void* alloc_numa_aligned(size_t bytes, size_t alignment, int numa_node) noexcept {
    if (bytes == 0) return nullptr;
    if (alignment < sizeof(void*)) alignment = sizeof(void*);
    // Round alignment up to a power of 2 as required by posix_memalign / _aligned_malloc.
    if ((alignment & (alignment - 1)) != 0) {
        size_t pow2 = sizeof(void*);
        while (pow2 < alignment && pow2 <= (std::numeric_limits<size_t>::max() >> 1)) {
            pow2 <<= 1;
        }
        alignment = pow2;
    }

#if defined(NVXK_ENABLE_HWLOC)
    const TopologyInfo& info = cached_topology();
    if (info.hwloc_active && info.numa_supported && numa_node >= 0 && numa_node < info.numa_nodes) {
        hwloc_topology_t topo = shared_hwloc_topology();
        if (topo) {
            hwloc_obj_t node_obj = hwloc_get_obj_by_type(topo, HWLOC_OBJ_NUMANODE,
                                                         static_cast<unsigned>(numa_node));
            void* ptr = nullptr;
            if (node_obj && node_obj->nodeset) {
                ptr = hwloc_alloc_membind(topo, bytes, node_obj->nodeset,
                                          HWLOC_MEMBIND_BIND, HWLOC_MEMBIND_BYNODESET);
            }
            if (ptr) {
                try {
                    std::lock_guard<std::mutex> lock(hwloc_alloc_mutex());
                    hwloc_alloc_ptrs().insert(ptr);
                } catch (...) {
                    hwloc_free(topo, ptr, bytes);
                    ptr = nullptr;
                }
                if (ptr) return ptr;
            }
        }
    }
#else
    (void)numa_node;
#endif

#if defined(_WIN32)
    return _aligned_malloc(bytes, alignment);
#else
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, bytes) != 0) return nullptr;
    return ptr;
#endif
}

void free_numa_aligned(void* ptr, size_t bytes) noexcept {
    if (!ptr) return;
#if defined(NVXK_ENABLE_HWLOC)
    bool allocated_by_hwloc = false;
    {
        std::lock_guard<std::mutex> lock(hwloc_alloc_mutex());
        auto it = hwloc_alloc_ptrs().find(ptr);
        if (it != hwloc_alloc_ptrs().end()) {
            hwloc_alloc_ptrs().erase(it);
            allocated_by_hwloc = true;
        }
    }
    if (allocated_by_hwloc) {
        hwloc_topology_t topo = shared_hwloc_topology();
        if (topo) {
            hwloc_free(topo, ptr, bytes);
            return;
        }
    }
#endif
    (void)bytes;
#if defined(_WIN32)
    _aligned_free(ptr);
#else
    std::free(ptr);
#endif
}

std::string format_summary(const TopologyInfo& info) {
    std::ostringstream oss;
    oss << "Topology Backend : " << info.backend_name
        << " (hwloc_active=" << (info.hwloc_active ? "yes" : "no") << ")\n";
    oss << "Packages / Cores : " << info.packages << " socket(s), "
        << info.physical_cores << " physical core(s), "
        << info.logical_pus << " logical PU(s) (SMT=" << info.smt_ratio << "x)\n";
    oss << "NUMA Nodes       : " << info.numa_nodes
        << " (numa_bind=" << (info.numa_supported ? "supported" : "single-node/unavailable")
        << ", cpu_affinity=" << (info.affinity_supported ? "supported" : "unavailable") << ")\n";
    oss << "Caches           : L1d=" << (info.l1d_bytes / 1024) << " KiB, "
        << "L2=" << (info.l2_bytes / 1024) << " KiB, "
        << "L3=" << (info.l3_bytes / 1024) << " KiB "
        << "(line=" << info.cache_line_bytes << " B)\n";
    return oss.str();
}

}  // namespace topology
}  // namespace nvxk
````

## File: src/nvxk_hw.cpp
````cpp
#include <nvxk.h>
#include <nvxk/topology.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
#include <intrin.h>
#define XK_X86_CPUID 1
#elif (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#include <cpuid.h>
#define XK_X86_CPUID 1
#else
#define XK_X86_CPUID 0
#endif

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

#if XK_X86_CPUID
void xk_cpuid_ex(uint32_t leaf, uint32_t subleaf, uint32_t regs[4]) {
#if defined(_MSC_VER)
    int tmp[4] = {0, 0, 0, 0};
    __cpuidex(tmp, static_cast<int>(leaf), static_cast<int>(subleaf));
    for (int i = 0; i < 4; ++i) regs[i] = static_cast<uint32_t>(tmp[i]);
#else
    unsigned int a = 0, b = 0, c = 0, d = 0;
    __cpuid_count(leaf, subleaf, a, b, c, d);
    regs[0] = a;
    regs[1] = b;
    regs[2] = c;
    regs[3] = d;
#endif
}

uint64_t xk_xgetbv(uint32_t index) {
#if defined(_MSC_VER)
    return _xgetbv(index);
#else
    uint32_t eax = 0, edx = 0;
    __asm__ __volatile__("xgetbv" : "=a"(eax), "=d"(edx) : "c"(index));
    return (static_cast<uint64_t>(edx) << 32) | eax;
#endif
}
#endif

std::string trim_spaces(std::string s) {
    const size_t first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

int detect_physical_cores(int logical_threads) {
#if defined(_WIN32)
    DWORD len = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &len);
    if (len > 0) {
        std::vector<char> buf(len);
        if (GetLogicalProcessorInformationEx(
                RelationProcessorCore,
                reinterpret_cast<PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX>(buf.data()),
                &len)) {
            int cores = 0;
            size_t offset = 0;
            while (offset < len) {
                const auto* info =
                    reinterpret_cast<const SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX*>(
                        buf.data() + offset);
                if (info->Relationship == RelationProcessorCore) ++cores;
                offset += info->Size;
            }
            if (cores > 0) return cores;
        }
    }
#elif defined(__linux__)
    std::ifstream cpuinfo("/proc/cpuinfo");
    if (cpuinfo) {
        std::vector<std::pair<int, int>> pairs;
        int phys_id = -1;
        int core_id = -1;
        std::string line;
        while (std::getline(cpuinfo, line)) {
            if (line.empty()) {
                if (phys_id >= 0 && core_id >= 0) {
                    const std::pair<int, int> key(phys_id, core_id);
                    if (std::find(pairs.begin(), pairs.end(), key) == pairs.end()) {
                        pairs.push_back(key);
                    }
                }
                phys_id = -1;
                core_id = -1;
            } else if (line.find("physical id") == 0) {
                const size_t colon = line.find(':');
                if (colon != std::string::npos) {
                    phys_id = std::atoi(line.c_str() + colon + 1);
                }
            } else if (line.find("core id") == 0) {
                const size_t colon = line.find(':');
                if (colon != std::string::npos) {
                    core_id = std::atoi(line.c_str() + colon + 1);
                }
            }
        }
        if (phys_id >= 0 && core_id >= 0) {
            const std::pair<int, int> key(phys_id, core_id);
            if (std::find(pairs.begin(), pairs.end(), key) == pairs.end()) {
                pairs.push_back(key);
            }
        }
        if (!pairs.empty()) return static_cast<int>(pairs.size());
    }
#endif
    if (logical_threads >= 4 && (logical_threads % 2 == 0)) {
        return logical_threads / 2;
    }
    return std::max(1, logical_threads);
}

#if XK_X86_CPUID
void detect_x86_caches(XK_HardwareInfo& info, uint32_t max_basic_leaf,
                       uint32_t max_ext_leaf) {
    auto parse_cache_leaf = [&](uint32_t leaf) {
        for (uint32_t sub = 0; sub < 16; ++sub) {
            uint32_t r[4] = {0, 0, 0, 0};
            xk_cpuid_ex(leaf, sub, r);
            const uint32_t cache_type = r[0] & 0x1Fu;
            if (cache_type == 0) break;
            if (cache_type != 1 && cache_type != 3) continue;
            const uint32_t level = (r[0] >> 5) & 0x7u;
            const size_t line_size = static_cast<size_t>((r[1] & 0xFFFu) + 1u);
            const size_t partitions = static_cast<size_t>(((r[1] >> 12) & 0x3FFu) + 1u);
            const size_t ways = static_cast<size_t>(((r[1] >> 22) & 0x3FFu) + 1u);
            const size_t sets = static_cast<size_t>(r[2]) + 1u;
            const size_t total = ways * partitions * line_size * sets;
            if (total == 0) continue;
            if (level == 1 && cache_type == 1) info.l1d_bytes = total;
            else if (level == 2) info.l2_bytes = total;
            else if (level == 3) info.l3_bytes = total;
        }
    };

    if (info.vendor == "AuthenticAMD" && max_ext_leaf >= 0x8000001Du) {
        parse_cache_leaf(0x8000001Du);
    } else if (max_basic_leaf >= 0x04u) {
        parse_cache_leaf(0x04u);
    }
}
#endif

std::mutex& active_profile_mutex() {
    static std::mutex m;
    return m;
}

XK_HardwareProfile& active_profile_storage() {
    static XK_HardwareProfile profile = XK_default_hardware_profile();
    return profile;
}

}  // namespace

XK_HardwareInfo XK_detect_hardware() {
    XK_HardwareInfo info;

    int hw_threads = static_cast<int>(std::thread::hardware_concurrency());
#if defined(_OPENMP)
    const int omp_max = omp_get_max_threads();
    if (omp_max > 0) {
        hw_threads = (hw_threads > 0) ? std::min(hw_threads, omp_max) : omp_max;
    }
#endif
    if (hw_threads < 1) hw_threads = 1;
    info.logical_threads = hw_threads;
    info.physical_cores = std::min(hw_threads, detect_physical_cores(hw_threads));

#if defined(__ARM_NEON) || defined(__aarch64__)
    info.has_neon = true;
#endif

#if XK_X86_CPUID
    uint32_t r0[4] = {0, 0, 0, 0};
    xk_cpuid_ex(0, 0, r0);
    const uint32_t max_basic = r0[0];

    char vendor_buf[13] = {};
    std::memcpy(vendor_buf + 0, &r0[1], 4);
    std::memcpy(vendor_buf + 4, &r0[3], 4);
    std::memcpy(vendor_buf + 8, &r0[2], 4);
    info.vendor = trim_spaces(std::string(vendor_buf));

    uint32_t rext[4] = {0, 0, 0, 0};
    xk_cpuid_ex(0x80000000u, 0, rext);
    const uint32_t max_ext = rext[0];
    if (max_ext >= 0x80000004u) {
        char brand_buf[49] = {};
        for (uint32_t i = 0; i < 3; ++i) {
            uint32_t rb[4] = {0, 0, 0, 0};
            xk_cpuid_ex(0x80000002u + i, 0, rb);
            std::memcpy(brand_buf + i * 16, rb, 16);
        }
        info.brand = trim_spaces(std::string(brand_buf));
    }

    if (max_basic >= 1u) {
        uint32_t r1[4] = {0, 0, 0, 0};
        xk_cpuid_ex(1, 0, r1);
        const bool osxsave = (r1[2] & (1u << 27)) != 0;
        const bool avx = (r1[2] & (1u << 28)) != 0;
        const bool fma = (r1[2] & (1u << 12)) != 0;
        bool ymm_enabled = false;
        bool zmm_enabled = false;
        if (osxsave && avx) {
            const uint64_t xcr0 = xk_xgetbv(0);
            ymm_enabled = ((xcr0 & 0x6u) == 0x6u);
            zmm_enabled = ymm_enabled && ((xcr0 & 0xE0u) == 0xE0u);
        }
        if (max_basic >= 7u && ymm_enabled) {
            uint32_t r7[4] = {0, 0, 0, 0};
            xk_cpuid_ex(7, 0, r7);
            info.has_avx2 = (r7[1] & (1u << 5)) != 0;
            info.has_fma = info.has_avx2 && fma;
            info.has_avx512f = zmm_enabled && ((r7[1] & (1u << 16)) != 0);
        }
    }

    detect_x86_caches(info, max_basic, max_ext);
#endif

    if (!XK_has_avx2_fma()) {
        info.has_avx2 = false;
        info.has_fma = false;
    }

    // v5: Prefer hwloc-discovered physical cores & cache hierarchy when hwloc is active
    {
        int h_phys = info.physical_cores;
        int h_log = info.logical_threads;
        size_t h_l1 = info.l1d_bytes;
        size_t h_l2 = info.l2_bytes;
        size_t h_l3 = info.l3_bytes;
        if (nvxk::topology::query_hwloc_overrides(h_phys, h_log, h_l1, h_l2, h_l3)) {
            info.physical_cores = h_phys;
            info.logical_threads = h_log;
            info.l1d_bytes = h_l1;
            info.l2_bytes = h_l2;
            info.l3_bytes = h_l3;
        }
    }

    return info;
}

XK_HardwareProfile XK_default_hardware_profile() {
    XK_HardwareProfile profile;
    profile.hw = XK_detect_hardware();
    profile.calibrated = false;
    profile.peak_gflops_1t = profile.hw.has_fma ? 90.0 : 12.0;
    profile.mem_bandwidth_gbs = 25.0;
    profile.omp_fork_overhead_us = 35.0;
    profile.omp_barrier_overhead_us = 6.0;
    profile.smt_efficiency = 0.12;
    return profile;
}

XK_HardwareProfile XK_calibrate_hardware(double budget_ms) {
    using namespace std::chrono;
    XK_HardwareProfile profile = XK_default_hardware_profile();
    const auto t_start = steady_clock::now();
    const double budget_sec = std::max(0.02, budget_ms * 1e-3);

    // 1. Measure single-thread GEMM peak throughput (256^3) using default kernel path
    {
        const size_t N = 256;
        const bool use_asm = XK_has_avx2_asm_kernel();
        std::vector<float> A(N * N, 0.5f), B(N * N, 0.25f), C(N * N, 0.0f);
        if (use_asm) XK_gemm_avx2_asm(A.data(), B.data(), C.data(), N, N, N);
        else XK_gemm_avx2(A.data(), B.data(), C.data(), N, N, N);  // warm-up

        double best_sec = 1e9;
        for (int r = 0; r < 5; ++r) {
            const auto s = steady_clock::now();
            if (use_asm) XK_gemm_avx2_asm(A.data(), B.data(), C.data(), N, N, N);
            else XK_gemm_avx2(A.data(), B.data(), C.data(), N, N, N);
            const auto e = steady_clock::now();
            const double dt = duration<double>(e - s).count();
            if (dt > 0.0 && dt < best_sec) best_sec = dt;
            if (duration<double>(e - t_start).count() > budget_sec * 0.35) break;
        }
        if (best_sec < 1e8 && best_sec > 0.0) {
            const double flops = 2.0 * N * N * N;
            profile.peak_gflops_1t = (flops / best_sec) * 1e-9;
        }
    }

    // 2. Measure streaming memory bandwidth (> 2x L3, capped at 8M floats)
    if (duration<double>(steady_clock::now() - t_start).count() < budget_sec * 0.65) {
        const size_t target_bytes = std::max(profile.hw.l3_bytes * 2,
                                             static_cast<size_t>(16 * 1024 * 1024));
        const size_t count = std::min(target_bytes / sizeof(float),
                                      static_cast<size_t>(8 * 1024 * 1024));
        std::vector<float> a(count, 1.0f), b(count, 2.0f), c(count, 0.0f);
        vector_add_avx2(a.data(), b.data(), c.data(), count);  // warm-up
        double best_sec = 1e9;
        for (int r = 0; r < 3; ++r) {
            const auto s = steady_clock::now();
            vector_add_avx2(a.data(), b.data(), c.data(), count);
            const auto e = steady_clock::now();
            const double dt = duration<double>(e - s).count();
            if (dt > 0.0 && dt < best_sec) best_sec = dt;
            if (duration<double>(e - t_start).count() > budget_sec * 0.72) break;
        }
        if (best_sec < 1e8 && best_sec > 0.0) {
            profile.mem_bandwidth_gbs =
                (3.0 * static_cast<double>(count) * sizeof(float) / best_sec) * 1e-9;
        }
    }

    // 3. Measure OpenMP fork/join + barrier overhead
#if defined(_OPENMP)
    if (profile.hw.logical_threads >= 2 &&
        duration<double>(steady_clock::now() - t_start).count() < budget_sec * 0.85) {
        const int test_threads = std::min(profile.hw.physical_cores >= 2
                                              ? profile.hw.physical_cores
                                              : 2,
                                          profile.hw.logical_threads);
        volatile int sink = 0;
        constexpr int kBatches = 9;
        constexpr int kRepsPerBatch = 8;
        #pragma omp parallel num_threads(test_threads)
        {
            #pragma omp atomic
            sink += 1;
        }

        std::vector<double> call_samples_us;
        std::vector<double> barrier_samples_us;
        call_samples_us.reserve(kBatches);
        barrier_samples_us.reserve(kBatches);

        for (int b = 0; b < kBatches; ++b) {
            const auto s1 = steady_clock::now();
            for (int it = 0; it < kRepsPerBatch; ++it) {
                #pragma omp parallel num_threads(test_threads)
                {
                    #pragma omp barrier
                }
            }
            const auto e1 = steady_clock::now();
            call_samples_us.push_back(
                (duration<double>(e1 - s1).count() / static_cast<double>(kRepsPerBatch)) * 1e6);

            const auto s2 = steady_clock::now();
            #pragma omp parallel num_threads(test_threads)
            {
                for (int it = 0; it < kRepsPerBatch; ++it) {
                    #pragma omp barrier
                }
            }
            const auto e2 = steady_clock::now();
            barrier_samples_us.push_back(
                (duration<double>(e2 - s2).count() / static_cast<double>(kRepsPerBatch)) * 1e6);
        }

        std::sort(call_samples_us.begin(), call_samples_us.end());
        std::sort(barrier_samples_us.begin(), barrier_samples_us.end());
        const double med_call_us = call_samples_us[kBatches / 2];
        const double med_barrier_us = barrier_samples_us[kBatches / 2];

        profile.omp_barrier_overhead_us = std::max(1.0, std::min(150.0, med_barrier_us));
        profile.omp_fork_overhead_us =
            std::max(5.0, std::min(250.0, med_call_us - profile.omp_barrier_overhead_us));
        (void)sink;
    }

    // 4. Empirically calibrate SMT scaling efficiency when logical_threads > physical_cores
    if (profile.hw.logical_threads > profile.hw.physical_cores &&
        profile.hw.physical_cores >= 2 &&
        duration<double>(steady_clock::now() - t_start).count() < budget_sec) {
        const size_t N = XK_has_avx2_fma() ? 512 : 128;
        std::vector<float> A(N * N, 0.5f), B(N * N, 0.25f), C(N * N, 0.0f);
        const int phys = profile.hw.physical_cores;
        const int logt = profile.hw.logical_threads;

        // Warmup both thread counts, then measure median-of-3 interleaved samples
        XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, phys);
        XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, logt);
        double phys_samples[3] = {0.0, 0.0, 0.0};
        double log_samples[3] = {0.0, 0.0, 0.0};
        for (int s = 0; s < 3; ++s) {
            const auto sp = steady_clock::now();
            XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, phys);
            const auto ep = steady_clock::now();
            phys_samples[s] = duration<double>(ep - sp).count();

            const auto sl = steady_clock::now();
            XK_gemm_omp(A.data(), B.data(), C.data(), N, N, N, logt);
            const auto el = steady_clock::now();
            log_samples[s] = duration<double>(el - sl).count();
        }
        std::sort(phys_samples, phys_samples + 3);
        std::sort(log_samples, log_samples + 3);
        const double t_phys = phys_samples[1];
        const double t_log = log_samples[1];

        if (t_phys > 0.0 && t_log > 0.0) {
            const double extra_ratio = (t_phys / t_log) - 1.0;
            const double smt_per_thread =
                (extra_ratio * static_cast<double>(phys)) /
                static_cast<double>(logt - phys);
            profile.smt_efficiency = std::max(0.0, std::min(0.45, smt_per_thread));
        }
    }
#endif

    profile.calibrated = true;
    return profile;
}

bool XK_save_hardware_profile(const XK_HardwareProfile& profile,
                              const std::string& path) {
    std::ofstream out(path.c_str());
    if (!out) return false;
    out << "nvxk_profile_version=1\n";
    out << "vendor=" << profile.hw.vendor << "\n";
    out << "brand=" << profile.hw.brand << "\n";
    out << "physical_cores=" << profile.hw.physical_cores << "\n";
    out << "logical_threads=" << profile.hw.logical_threads << "\n";
    out << "l1d_bytes=" << profile.hw.l1d_bytes << "\n";
    out << "l2_bytes=" << profile.hw.l2_bytes << "\n";
    out << "l3_bytes=" << profile.hw.l3_bytes << "\n";
    out << "has_avx2=" << (profile.hw.has_avx2 ? 1 : 0) << "\n";
    out << "has_fma=" << (profile.hw.has_fma ? 1 : 0) << "\n";
    out << "has_avx512f=" << (profile.hw.has_avx512f ? 1 : 0) << "\n";
    out << "calibrated=" << (profile.calibrated ? 1 : 0) << "\n";
    out << "peak_gflops_1t=" << profile.peak_gflops_1t << "\n";
    out << "mem_bandwidth_gbs=" << profile.mem_bandwidth_gbs << "\n";
    out << "omp_fork_overhead_us=" << profile.omp_fork_overhead_us << "\n";
    out << "omp_barrier_overhead_us=" << profile.omp_barrier_overhead_us << "\n";
    out << "smt_efficiency=" << profile.smt_efficiency << "\n";
    return static_cast<bool>(out.flush());
}

bool XK_load_hardware_profile(const std::string& path,
                              XK_HardwareProfile& out_profile) {
    std::ifstream in(path.c_str());
    if (!in) return false;

    XK_HardwareProfile loaded = XK_default_hardware_profile();
    bool saw_version = false;
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = trim_spaces(line.substr(0, eq));
        const std::string val = trim_spaces(line.substr(eq + 1));
        if (key == "nvxk_profile_version") saw_version = (val == "1");
        else if (key == "vendor") loaded.hw.vendor = val;
        else if (key == "brand") loaded.hw.brand = val;
        else if (key == "physical_cores") loaded.hw.physical_cores = std::atoi(val.c_str());
        else if (key == "logical_threads") loaded.hw.logical_threads = std::atoi(val.c_str());
        else if (key == "l1d_bytes") loaded.hw.l1d_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "l2_bytes") loaded.hw.l2_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "l3_bytes") loaded.hw.l3_bytes = static_cast<size_t>(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "has_avx2") loaded.hw.has_avx2 = (val == "1");
        else if (key == "has_fma") loaded.hw.has_fma = (val == "1");
        else if (key == "has_avx512f") loaded.hw.has_avx512f = (val == "1");
        else if (key == "calibrated") loaded.calibrated = (val == "1");
        else if (key == "peak_gflops_1t") loaded.peak_gflops_1t = std::atof(val.c_str());
        else if (key == "mem_bandwidth_gbs") loaded.mem_bandwidth_gbs = std::atof(val.c_str());
        else if (key == "omp_fork_overhead_us") loaded.omp_fork_overhead_us = std::atof(val.c_str());
        else if (key == "omp_barrier_overhead_us") loaded.omp_barrier_overhead_us = std::atof(val.c_str());
        else if (key == "smt_efficiency") loaded.smt_efficiency = std::atof(val.c_str());
    }
    if (!saw_version) return false;
    if (loaded.hw.physical_cores < 1 ||
        loaded.hw.logical_threads < loaded.hw.physical_cores ||
        loaded.hw.l1d_bytes < 4096 ||
        loaded.hw.l2_bytes < 16384 ||
        loaded.hw.l3_bytes < 65536 ||
        !std::isfinite(loaded.peak_gflops_1t) || loaded.peak_gflops_1t <= 0.0 ||
        !std::isfinite(loaded.mem_bandwidth_gbs) || loaded.mem_bandwidth_gbs <= 0.0 ||
        !std::isfinite(loaded.omp_fork_overhead_us) || loaded.omp_fork_overhead_us < 0.0 ||
        !std::isfinite(loaded.omp_barrier_overhead_us) || loaded.omp_barrier_overhead_us < 0.0 ||
        !std::isfinite(loaded.smt_efficiency) ||
        loaded.smt_efficiency < 0.0 || loaded.smt_efficiency > 1.0) {
        return false;
    }
    const bool runtime_avx2_fma = XK_has_avx2_fma();
    if (!runtime_avx2_fma) {
        loaded.hw.has_avx2 = false;
        loaded.hw.has_fma = false;
    }
    out_profile = loaded;
    return true;
}

void XK_set_active_profile(const XK_HardwareProfile& profile) {
    std::lock_guard<std::mutex> lock(active_profile_mutex());
    active_profile_storage() = profile;
}

XK_HardwareProfile XK_get_active_profile() {
    std::lock_guard<std::mutex> lock(active_profile_mutex());
    return active_profile_storage();
}
````

## File: src/nvxk_planner.cpp
````cpp
#include <nvxk.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

#if defined(_OPENMP)
#include <omp.h>
#endif

namespace {

size_t round_down_multiple(size_t val, size_t mult, size_t min_val) {
    if (val < min_val) return min_val;
    return (val / mult) * mult;
}

size_t blis_workspace_bytes(size_t M, size_t K, size_t N,
                            size_t elem_bytes,
                            size_t mc, size_t kc, size_t nc,
                            int threads) {
    const size_t mr = 6;
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    const size_t align_elems = (elem_bytes >= 64) ? 1 : (64 / elem_bytes);
    const size_t t_sz = static_cast<size_t>(std::max(1, threads));
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, mc), mr);
    const size_t kc_cap = std::min(K, kc);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, nc), nr);
    const size_t b_bytes =
        xk_detail::checked_element_count(
            xk_detail::checked_element_count(kc_cap, nc_cap), elem_bytes);
    const size_t a_slot = xk_detail::checked_round_up(
        xk_detail::checked_element_count(mc_cap, kc_cap), align_elems);
    const size_t a_bytes =
        xk_detail::checked_element_count(
            xk_detail::checked_element_count(a_slot, t_sz), elem_bytes);
    if (b_bytes > std::numeric_limits<size_t>::max() - a_bytes) {
        return std::numeric_limits<size_t>::max();
    }
    return b_bytes + a_bytes;
}

bool compute_cache_blocking(size_t M, size_t K, size_t N,
                            size_t elem_bytes,
                            const XK_HardwareInfo& hw,
                            int threads,
                            size_t memory_budget_bytes,
                            size_t manual_mc, size_t manual_kc, size_t manual_nc,
                            size_t& out_mc, size_t& out_kc, size_t& out_nc,
                            bool& out_smt_l2_shared,
                            bool& out_budget_clamped) {
    const size_t mr = 6;
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    out_budget_clamped = false;

    // 1. KC from L1d: (MR + NR) * KC * elem_bytes <= ~70% of L1d
    const size_t l1_budget = std::max(static_cast<size_t>(16 * 1024),
                                      (hw.l1d_bytes * 7) / 10);
    size_t kc = l1_budget / ((mr + nr) * elem_bytes);
    const size_t kc_max = (elem_bytes == sizeof(double)) ? 256 : 512;
    kc = std::min(std::max(kc, static_cast<size_t>(64)), kc_max);
    kc = round_down_multiple(kc, 16, 64);

    // 2. MC from effective L2 per thread (halve L2 budget when SMT threads share L2)
    out_smt_l2_shared = (threads > hw.physical_cores) && (hw.physical_cores > 0);
    const size_t eff_l2 = out_smt_l2_shared ? (hw.l2_bytes / 2) : hw.l2_bytes;
    const size_t l2_budget = std::max(static_cast<size_t>(32 * 1024),
                                      (eff_l2 * 55) / 100);
    size_t mc = l2_budget / (kc * elem_bytes);
    const size_t mc_max = (elem_bytes == sizeof(double)) ? 120 : 240;
    mc = std::min(std::max(mc, mr), mc_max);
    mc = round_down_multiple(mc, mr, mr);

    // 3. NC from L3: KC * NC * elem_bytes <= ~25% of L3
    const size_t l3_budget = std::max(static_cast<size_t>(256 * 1024),
                                      hw.l3_bytes / 4);
    size_t nc = l3_budget / (kc * elem_bytes);
    const size_t nc_max = (elem_bytes == sizeof(double)) ? 1024 : 2048;
    nc = std::min(std::max(nc, nr), nc_max);
    nc = round_down_multiple(nc, nr, nr);

    // Apply manual overrides BEFORE budget enforcement so memory budget is always respected
    if (manual_mc > 0) mc = std::max(mr, manual_mc);
    if (manual_kc > 0) kc = std::max(static_cast<size_t>(1), manual_kc);
    if (manual_nc > 0) nc = std::max(nr, manual_nc);

    // 4. Enforce explicit/workspace memory budget gracefully down to minimum tile (mr x 1 x nr)
    bool fits_budget = true;
    if (memory_budget_bytes > 0) {
        while (blis_workspace_bytes(M, K, N, elem_bytes, mc, kc, nc, threads) >
               memory_budget_bytes) {
            out_budget_clamped = true;
            if (nc > nr) {
                nc = round_down_multiple(nc / 2, nr, nr);
            } else if (mc > mr) {
                mc = round_down_multiple(mc / 2, mr, mr);
            } else if (kc > 16) {
                kc = round_down_multiple(kc / 2, 16, 16);
            } else if (kc > 1) {
                kc = std::max(static_cast<size_t>(1), kc / 2);
            } else {
                fits_budget = false;
                break;
            }
        }
    }

    out_mc = mc;
    out_kc = kc;
    out_nc = nc;
    return fits_budget;
}

XK_ParallelAxis choose_axis(size_t M, size_t N, size_t elem_bytes,
                            int threads, XK_ParallelAxis requested) {
    if (threads <= 1) return XK_ParallelAxis::None;
    if (requested == XK_ParallelAxis::AxisM || requested == XK_ParallelAxis::AxisN) {
        return requested;
    }
    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    const size_t m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t n_slabs = (N / nr) + ((N % nr) != 0 ? 1 : 0);
    // On i7-7700-class L2/L3 configurations, medium square FP32 workloads
    // around 512 columns benefit from N-axis ownership: it reduces
    // collaborative M-axis packing barriers and improves B-slab reuse.
    if (threads == 4 && elem_bytes == sizeof(float) &&
        M == N && M >= 384 && M <= 512) {
        return XK_ParallelAxis::AxisN;
    }
    if (m_panels < static_cast<size_t>(threads) && n_slabs > m_panels) {
        return XK_ParallelAxis::AxisN;
    }
    return XK_ParallelAxis::AxisM;
}

double predict_time_us(size_t M, size_t K, size_t N,
                       size_t elem_bytes,
                       size_t mc, size_t kc, size_t nc,
                       int threads, XK_ParallelAxis axis,
                       bool is_thin_m,
                       const XK_HardwareProfile& profile,
                       double& out_omp_overhead_us) {
    const double flops = 2.0 * static_cast<double>(M) *
                         static_cast<double>(K) * static_cast<double>(N);
    const double total_bytes =
        (static_cast<double>(M) * K + static_cast<double>(K) * N +
         static_cast<double>(M) * N) *
        static_cast<double>(elem_bytes);

    // f64 AVX2 has half the FLOP/cycle throughput of f32 AVX2
    const double precision_scale = (elem_bytes == sizeof(double)) ? 0.5 : 1.0;
    const double peak_1t = std::max(1.0, profile.peak_gflops_1t * precision_scale);
    const double mem_bw_1t = std::max(1.0, profile.mem_bandwidth_gbs);

    const int phys = std::max(1, profile.hw.physical_cores);
    double eff_cores = 1.0;
    if (threads <= phys) {
        eff_cores = static_cast<double>(threads);
    } else {
        const int extra_smt = threads - phys;
        eff_cores = static_cast<double>(phys) +
                    static_cast<double>(extra_smt) * profile.smt_efficiency;
    }

    const double bw_scale =
        (threads <= 1) ? 1.0 : std::min(2.4, 1.0 + 0.70 * (eff_cores - 1.0));
    const double eff_bw = mem_bw_1t * bw_scale;

    const size_t nr = (elem_bytes == sizeof(double)) ? 8 : 16;
    double imbalance = 1.0;
    if (threads > 1) {
        const size_t work_units =
            (axis == XK_ParallelAxis::AxisN)
                ? ((N / nr) + ((N % nr) != 0 ? 1 : 0))
                : ((M / 6) + ((M % 6) != 0 ? 1 : 0));
        if (work_units == 0) {
            imbalance = static_cast<double>(threads);
        } else {
            const size_t max_per_thread =
                (work_units + static_cast<size_t>(threads) - 1) /
                static_cast<size_t>(threads);
            imbalance = (static_cast<double>(max_per_thread) * threads) /
                        static_cast<double>(work_units);
        }
    }

    const double k_blocks = std::max(1.0, std::ceil(static_cast<double>(K) / kc));
    const double n_blocks = std::max(1.0, std::ceil(static_cast<double>(N) / nc));
    const double kc_eff =
        (kc >= 128) ? 1.0 : (0.75 + 0.25 * (static_cast<double>(kc) / 128.0));

    const double eff_gflops = (peak_1t * eff_cores * kc_eff) / imbalance;
    const double t_compute_us = (flops / (eff_gflops * 1e9)) * 1e6;
    const double t_mem_us = (total_bytes / (eff_bw * 1e9)) * 1e6;

    double smt_penalty = 1.0;
    if (threads > phys && flops < 1e8) {
        smt_penalty = 1.25;
    }

    out_omp_overhead_us = 0.0;
    if (threads > 1) {
        const double thread_scale = 0.65 + 0.12 * static_cast<double>(threads);
        if (is_thin_m || axis == XK_ParallelAxis::AxisN) {
            const double num_barriers = is_thin_m ? 0.0 : std::max(0.0, n_blocks - 1.0);
            out_omp_overhead_us =
                (profile.omp_fork_overhead_us +
                 num_barriers * profile.omp_barrier_overhead_us) *
                thread_scale;
        } else {
            const double num_barriers = std::max(1.0, n_blocks * k_blocks * 2.0 - 1.0);
            const double coherency_us =
                32.0 * (eff_cores - 1.0) / std::max(1.0, eff_cores);
            out_omp_overhead_us =
                (profile.omp_fork_overhead_us +
                 num_barriers * profile.omp_barrier_overhead_us +
                 coherency_us) *
                thread_scale;
        }
    }

    (void)mc;
    return std::max(t_compute_us, t_mem_us) * smt_penalty + out_omp_overhead_us;
}

}  // namespace

XK_ExecutionPlan XK_plan_gemm(const XK_WorkloadDesc& workload,
                              const XK_HardwareProfile& profile) {
    XK_ExecutionPlan plan;
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    const size_t eb = (workload.elem_bytes == 0) ? sizeof(float) : workload.elem_bytes;

    const double flops = 2.0 * static_cast<double>(M) *
                         static_cast<double>(K) * static_cast<double>(N);
    const double bytes =
        (static_cast<double>(M) * K + static_cast<double>(K) * N +
         static_cast<double>(M) * N) *
        static_cast<double>(eb);
    const double ai = (bytes > 0.0) ? (flops / bytes) : 0.0;
    const double ridge =
        (profile.peak_gflops_1t * ((eb == sizeof(double)) ? 0.5 : 1.0)) /
        std::max(1.0, profile.mem_bandwidth_gbs);

    plan.explanation.arithmetic_intensity = ai;
    plan.explanation.is_compute_bound = (ai >= ridge);

    const bool use_avx2 = profile.hw.has_avx2 && profile.hw.has_fma && XK_has_avx2_fma();
    const bool use_thin_m =
        use_avx2 && (eb == sizeof(float)) &&
        (M >= 1 && M <= 4) && (N >= 16) && (K >= 8) &&
        (workload.mode == XK_ExecMode::Auto ||
         (workload.manual_mc == 0 && workload.manual_kc == 0 &&
          workload.manual_nc == 0 && workload.manual_axis != XK_ParallelAxis::AxisM));

    const bool use_thin_n =
        !use_thin_m && use_avx2 && (eb == sizeof(float)) &&
        (N >= 1 && N <= 4) && (M >= 16) && (K >= 8) &&
        (workload.mode == XK_ExecMode::Auto ||
         (workload.manual_mc == 0 && workload.manual_kc == 0 &&
          workload.manual_nc == 0 && workload.manual_axis != XK_ParallelAxis::AxisN));

    if (!use_avx2) {
        plan.kernel = XK_KernelKind::ScalarIkj;
    } else if (use_thin_m) {
        plan.kernel = XK_KernelKind::Avx2ThinM;
    } else if (use_thin_n) {
        plan.kernel = XK_KernelKind::Avx2ThinN;
    } else if (workload.prefer_asm_kernel && eb == sizeof(float) &&
               XK_has_avx2_asm_kernel()) {
        plan.kernel = XK_KernelKind::Avx2Blis6x16Asm;
    } else {
        plan.kernel = XK_KernelKind::Avx2Blis6x16;
    }

    int max_threads = 1;
#if defined(_OPENMP)
    max_threads = std::max(1, std::min(profile.hw.logical_threads, omp_get_max_threads()));
#endif

    std::vector<int> candidates;
    if (workload.mode == XK_ExecMode::Manual) {
        const int req = std::max(1, workload.manual_threads);
        candidates.push_back(std::min(req, max_threads));
    } else {
        candidates.push_back(1);
        for (int t = 2; t <= profile.hw.physical_cores && t <= max_threads; t *= 2) {
            candidates.push_back(t);
        }
        if (profile.hw.physical_cores > 1 &&
            profile.hw.physical_cores <= max_threads &&
            std::find(candidates.begin(), candidates.end(), profile.hw.physical_cores) ==
                candidates.end()) {
            candidates.push_back(profile.hw.physical_cores);
        }
        if (max_threads > profile.hw.physical_cores) {
            candidates.push_back(max_threads);
        }
    }

    const bool needs_blis_ws =
        (plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);

    size_t mc1 = 120, kc1 = 256, nc1 = 1024;
    bool smt1 = false, clamp1 = false;
    const bool fits_1t = compute_cache_blocking(
        M, K, N, eb, profile.hw, 1, workload.memory_budget_bytes,
        workload.manual_mc, workload.manual_kc, workload.manual_nc,
        mc1, kc1, nc1, smt1, clamp1);

    double omp1 = 0.0;
    const bool is_thin_stream = use_thin_m || use_thin_n;
    const double t1_us = predict_time_us(M, K, N, eb, mc1, kc1, nc1, 1,
                                         XK_ParallelAxis::None, is_thin_stream,
                                         profile, omp1);

    int best_t = candidates[0];
    size_t best_mc = mc1, best_kc = kc1, best_nc = nc1;
    bool best_smt = false, best_clamped = clamp1;
    XK_ParallelAxis best_axis = XK_ParallelAxis::None;
    double best_time = 1e30;
    double best_omp = 0.0;
    bool found_fitting_blis = false;

    for (size_t i = 0; i < candidates.size(); ++i) {
        int t = candidates[i];
        size_t mc = 120, kc = 256, nc = 1024;
        bool smt = false, clamped = false;
        bool fits = compute_cache_blocking(
            M, K, N, eb, profile.hw, t, workload.memory_budget_bytes,
            workload.manual_mc, workload.manual_kc, workload.manual_nc,
            mc, kc, nc, smt, clamped);

        // In Manual mode under a tight budget, step down thread count until workspace fits
        if (needs_blis_ws && workload.mode == XK_ExecMode::Manual && !fits && t > 1) {
            while (t > 1 && !fits) {
                --t;
                fits = compute_cache_blocking(
                    M, K, N, eb, profile.hw, t, workload.memory_budget_bytes,
                    workload.manual_mc, workload.manual_kc, workload.manual_nc,
                    mc, kc, nc, smt, clamped);
            }
        }

        if (needs_blis_ws && workload.mode == XK_ExecMode::Auto && !fits && t > 1) {
            continue;
        }

        const XK_ParallelAxis axis =
            use_thin_m
                ? ((t > 1) ? XK_ParallelAxis::AxisN : XK_ParallelAxis::None)
                : (use_thin_n
                       ? ((t > 1) ? XK_ParallelAxis::AxisM : XK_ParallelAxis::None)
                       : choose_axis(M, N, eb, t, workload.manual_axis));
        double omp_us = 0.0;
        const double pred_us =
            predict_time_us(M, K, N, eb, mc, kc, nc, t, axis, is_thin_stream,
                            profile, omp_us);

        // Require >= 15% (2-core) or >= 25% (4+ core) predicted speedup before spawning threads
        const double min_mt_speedup = (profile.hw.physical_cores <= 2) ? 1.15 : 1.25;
        if (workload.mode == XK_ExecMode::Auto && t > 1 && pred_us > t1_us / min_mt_speedup) {
            continue;
        }
        if (pred_us < best_time) {
            best_time = pred_us;
            best_t = t;
            best_mc = mc;
            best_kc = kc;
            best_nc = nc;
            best_smt = smt;
            best_clamped = clamped;
            best_axis = axis;
            best_omp = omp_us;
            if (fits) found_fitting_blis = true;
        }
    }

    // Kaby Lake measurements favor the hand-tuned 6x16 ASM path at 1 thread,
    // while 4-thread square GEMM is neutral or slightly faster with intrinsics.
    // Keep the explicit ASM request only for the selected 1-thread execution.
    if (eb == sizeof(float) && best_t > 1 &&
        plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) {
        plan.kernel = XK_KernelKind::Avx2Blis6x16;
    }

    // If even 1-thread minimal BLIS tile exceeds memory_budget_bytes, degrade gracefully to 0-workspace ScalarIkj
    if (needs_blis_ws && workload.memory_budget_bytes > 0 && !found_fitting_blis && !fits_1t) {
        plan.kernel = XK_KernelKind::ScalarIkj;
        best_clamped = true;
    }

    plan.threads = best_t;
    plan.axis = best_axis;
    plan.mc = best_mc;
    plan.kc = best_kc;
    plan.nc = best_nc;

    if (plan.kernel == XK_KernelKind::Avx2ThinM || plan.kernel == XK_KernelKind::Avx2ThinN || plan.kernel == XK_KernelKind::ScalarIkj) {
        plan.required_workspace_bytes = 0;
    } else {
        plan.required_workspace_bytes =
            blis_workspace_bytes(M, K, N, eb, best_mc, best_kc, best_nc, best_t);
    }

    plan.explanation.predicted_1t_time_us = t1_us;
    plan.explanation.predicted_time_us = best_time;
    plan.explanation.predicted_omp_overhead_us = best_omp;
    plan.explanation.smt_l2_shared = best_smt;
    plan.explanation.budget_clamped = best_clamped;

    const char* kernel_name = "Scalar IKJ";
    if (plan.kernel == XK_KernelKind::Avx2ThinM) {
        kernel_name = "AVX2+FMA Thin-M Streaming (0-pack)";
    } else if (plan.kernel == XK_KernelKind::Avx2ThinN) {
        kernel_name = "AVX2+FMA Thin-N Streaming (0-pack)";
    } else if (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) {
        kernel_name = "AVX2+FMA BLIS 6x16 (ASM)";
    } else if (plan.kernel == XK_KernelKind::Avx2Blis6x16) {
        kernel_name = (eb == sizeof(double)) ? "AVX2+FMA BLIS 6x8 (f64)"
                                             : "AVX2+FMA BLIS 6x16";
    }

    std::ostringstream oss;
    oss << (workload.mode == XK_ExecMode::Manual ? "[Manual] " : "[Auto] ")
        << kernel_name
        << " | threads=" << best_t
        << " (phys=" << profile.hw.physical_cores
        << ", log=" << profile.hw.logical_threads << ")"
        << " | axis="
        << (best_axis == XK_ParallelAxis::AxisM
                ? "M"
                : (best_axis == XK_ParallelAxis::AxisN ? "N" : "None"))
        << " | block=(" << best_mc << "," << best_kc << "," << best_nc << ")"
        << " | AI=" << std::fixed << std::setprecision(1) << ai << " FLOP/B ("
        << (plan.explanation.is_compute_bound ? "compute-bound" : "memory-bound")
        << ")";
    if (best_smt) oss << " | SMT L2-halved";
    if (best_clamped) oss << " | budget-clamped";
    if (best_t == 1 && max_threads > 1 && workload.mode == XK_ExecMode::Auto) {
        oss << " | stayed 1T (OMP/coherency overhead dominates)";
    }
    plan.explanation.reason = oss.str();

    return plan;
}
````

## File: tests/nvxk_test.cpp
````cpp
#include <nvxk.h>
#include <nvxk_c.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
#if defined(_OPENMP)
#include <omp.h>
#endif

#define XK_CHECK(cond)                                                     \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Check failed: " << #cond << "\n";             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

#define XK_EXPECT_THROW(expr, ExType)                                      \
    do {                                                                   \
        bool caught_expected = false;                                      \
        try {                                                              \
            (void)(expr);                                                  \
        } catch (const ExType&) {                                          \
            caught_expected = true;                                        \
        } catch (const std::exception& e) {                                \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Unexpected exception for " << #expr << ": "   \
                      << e.what() << "\n";                                 \
            std::exit(EXIT_FAILURE);                                       \
        } catch (...) {                                                    \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Unknown exception for " << #expr << "\n";     \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
        if (!caught_expected) {                                            \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Expected " << #ExType << " for: " << #expr    \
                      << "\n";                                             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

template <typename T>
void fill_nan(std::vector<T>& v) {
    std::fill(v.begin(), v.end(), std::numeric_limits<T>::quiet_NaN());
}

void compute_ref_f64(const std::vector<float>& A, const std::vector<float>& B,
                     std::vector<double>& C_ref, size_t M, size_t K, size_t N) {
    C_ref.assign(M * N, 0.0);
    for (size_t i = 0; i < M; ++i) {
        for (size_t k = 0; k < K; ++k) {
            const double a_ik = static_cast<double>(A[i * K + k]);
            for (size_t j = 0; j < N; ++j) {
                C_ref[i * N + j] += a_ik * static_cast<double>(B[k * N + j]);
            }
        }
    }
}

void check_gemm_f32_close(const std::vector<double>& ref,
                          const std::vector<float>& got,
                          size_t K, double tol_scale = 1.0) {
    XK_CHECK(ref.size() == got.size());
    const double abs_tol = 1e-4 * tol_scale;
    const double rel_tol = (1e-4 + 1e-6 * static_cast<double>(K)) * tol_scale;
    for (size_t i = 0; i < got.size(); ++i) {
        XK_CHECK(std::isfinite(got[i]));
        const double diff = std::fabs(ref[i] - static_cast<double>(got[i]));
        const double scale = std::max(1.0, std::fabs(ref[i]));
        XK_CHECK(diff <= abs_tol + rel_tol * scale);
    }
}

void check_gemm_f64_close(const std::vector<double>& ref,
                          const std::vector<double>& got,
                          size_t K) {
    XK_CHECK(ref.size() == got.size());
    const double abs_tol = 1e-11;
    const double rel_tol = 1e-11 + 1e-13 * static_cast<double>(K);
    for (size_t i = 0; i < got.size(); ++i) {
        XK_CHECK(std::isfinite(got[i]));
        const double diff = std::fabs(ref[i] - got[i]);
        const double scale = std::max(1.0, std::fabs(ref[i]));
        XK_CHECK(diff <= abs_tol + rel_tol * scale);
    }
}

template <typename T>
void test_vector_add(const size_t* sizes, size_t size_count) {
    for (size_t s = 0; s < size_count; ++s) {
        const size_t count = sizes[s];
        std::vector<T> a(count), b(count), result(count);
        fill_nan(result);
        for (size_t i = 0; i < count; ++i) {
            a[i] = static_cast<T>(static_cast<int>(i % 23) - 11) / static_cast<T>(3);
            b[i] = static_cast<T>(static_cast<int>(i % 19) - 9) / static_cast<T>(5);
        }
        vector_add_avx2(a.data(), b.data(), result.data(), count);
        for (size_t i = 0; i < count; ++i) {
            const T expected = a[i] + b[i];
            const T scale = std::max(static_cast<T>(1), std::fabs(expected));
            const T tolerance = static_cast<T>(4) *
                                std::numeric_limits<T>::epsilon() * scale;
            XK_CHECK(std::isfinite(result[i]));
            XK_CHECK(std::fabs(result[i] - expected) <= tolerance);
        }
    }
    vector_add_avx2(static_cast<const T*>(nullptr),
                    static_cast<const T*>(nullptr),
                    static_cast<T*>(nullptr), 0);
    T buf[4] = {1, 2, 3, 4};
    XK_EXPECT_THROW(vector_add_avx2(static_cast<const T*>(nullptr), buf, buf, 4),
                    std::invalid_argument);
    XK_EXPECT_THROW(vector_add_avx2(buf, static_cast<const T*>(nullptr), buf, 4),
                    std::invalid_argument);
    XK_EXPECT_THROW(vector_add_avx2(buf, buf, static_cast<T*>(nullptr), 4),
                    std::invalid_argument);
}

void test_odd_and_large_k_gemm_f32() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 1, 1},
        {3, 5, 11},
        {6, 16, 16},
        {7, 13, 19},
        {13, 17, 23},
        {131, 263, 149}
    };

    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M;
        const size_t K = shapes[s].K;
        const size_t N = shapes[s].N;

        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.25f;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
        }

        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        fill_nan(C);
        XK_gemm_naive(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_ikj(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_avx2(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_avx2_asm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 7);
        check_gemm_f32_close(ref, C, K);

        fill_nan(C);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 64);
        check_gemm_f32_close(ref, C, K);

        int actual_threads = 0;
        fill_nan(C);
        XK_gemm_omp(A.data(), B.data(), C.data(), M, K, N, 2, &actual_threads);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(actual_threads >= 1 && actual_threads <= 2);
    }
}

void test_odd_and_large_k_gemm_f64() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 1, 1},
        {3, 5, 7},
        {6, 8, 8},
        {7, 13, 19},
        {67, 137, 73},
        {132, 260, 140}
    };

    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M;
        const size_t K = shapes[s].K;
        const size_t N = shapes[s].N;

        std::vector<double> A(M * K), B(K * N), C_ref(M * N), C_opt(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<double>(static_cast<int>(i % 13) - 6) * 0.125;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<double>(static_cast<int>(i % 11) - 5) * 0.25;
        }

        XK_gemm_ikj(A.data(), B.data(), C_ref.data(), M, K, N);

        fill_nan(C_opt);
        XK_gemm_avx2(A.data(), B.data(), C_opt.data(), M, K, N);
        check_gemm_f64_close(C_ref, C_opt, K);

        fill_nan(C_opt);
        XK_gemm(A.data(), B.data(), C_opt.data(), M, K, N);
        check_gemm_f64_close(C_ref, C_opt, K);

        // Explicit OpenMP f64 test via XK_gemm_f64_ex
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 2;
        int used = 0;
        fill_nan(C_opt);
        XK_gemm_f64_ex(A.data(), B.data(), C_opt.data(), wd, nullptr, nullptr, &used);
        check_gemm_f64_close(C_ref, C_opt, K);
    }
}

void test_thin_m_streaming_and_n_axis() {
    struct Shape { size_t M, K, N; };
    const Shape shapes[] = {
        {1, 137, 149},
        {2, 260, 257},
        {3, 73, 193},
        {4, 512, 512},
        {4, 33, 63},
        {5, 73, 193}
    };
    const int threads[] = {1, 2, 4};

    XK_Workspace ws(32 * 1024 * 1024);
    for (size_t s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
        const size_t M = shapes[s].M, K = shapes[s].K, N = shapes[s].N;
        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (size_t i = 0; i < M * K; ++i) {
            A[i] = static_cast<float>(static_cast<int>(i % 13) - 6) * 0.25f;
        }
        for (size_t i = 0; i < K * N; ++i) {
            B[i] = static_cast<float>(static_cast<int>(i % 11) - 5) * 0.25f;
        }
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        // Auto mode (selects Avx2ThinM for M<=4 on AVX2 CPUs)
        {
            XK_WorkloadDesc desc(M, K, N);
            desc.mode = XK_ExecMode::Auto;
            int used = 0;
            fill_nan(C);
            XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, K);
            if (XK_has_avx2_fma() && M <= 4 && N >= 16 && K >= 8) {
                XK_CHECK(p.kernel == XK_KernelKind::Avx2ThinM);
                XK_CHECK(p.required_workspace_bytes == 0);
            }
        }

        // Manual AxisN with explicit KC (exercises BLIS AxisN path)
        for (size_t ti = 0; ti < sizeof(threads) / sizeof(threads[0]); ++ti) {
            XK_WorkloadDesc desc(M, K, N);
            desc.mode = XK_ExecMode::Manual;
            desc.manual_threads = threads[ti];
            desc.manual_axis = XK_ParallelAxis::AxisN;
            desc.manual_kc = 384;

            int used = 0;
            fill_nan(C);
            XK_ExecutionPlan plan =
                XK_gemm_ex(A.data(), B.data(), C.data(), desc, &ws, nullptr, &used);
            check_gemm_f32_close(ref, C, K);
            XK_CHECK(used >= 1 && used <= threads[ti]);
#if defined(_OPENMP)
            if (threads[ti] > 1) {
                XK_CHECK(plan.axis == XK_ParallelAxis::AxisN);
            }
#endif
        }
    }
}

void test_differential_randomized_shapes() {
    std::mt19937 rng(20261124);
    std::uniform_real_distribution<float> dist(-2.0f, 2.0f);
    std::uniform_int_distribution<size_t> dim_dist(1, 140);

    XK_Workspace ws(2 * 1024 * 1024);  // tight 2 MiB budget tests graceful clamping too
    for (int trial = 0; trial < 25; ++trial) {
        const size_t M = dim_dist(rng);
        const size_t K = dim_dist(rng);
        const size_t N = dim_dist(rng);

        std::vector<float> A(M * K), B(K * N), C_auto(M * N), C_asm(M * N);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);

        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        XK_WorkloadDesc wd(M, K, N);
        wd.mode = XK_ExecMode::Auto;
        fill_nan(C_auto);
        XK_gemm_ex(A.data(), B.data(), C_auto.data(), wd, &ws);
        check_gemm_f32_close(ref, C_auto, K);

        wd.prefer_asm_kernel = true;
        fill_nan(C_asm);
        XK_gemm_ex(A.data(), B.data(), C_asm.data(), wd, &ws);
        check_gemm_f32_close(ref, C_asm, K);
    }
}

void test_graceful_memory_budget_clamping() {
    // Custom workspace with tight 128 KiB budget must NOT throw on 256^3 when using XK_gemm_ex
    const size_t N = 256;
    std::vector<float> A(N * N, 0.25f), B(N * N, 0.5f), C(N * N, 0.0f);
    std::vector<double> ref;
    compute_ref_f64(A, B, ref, N, N, N);

    XK_Workspace tight_ws(128 * 1024);
    XK_WorkloadDesc wd(N, N, N);
    wd.mode = XK_ExecMode::Manual;
    wd.manual_threads = 1;
    XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &tight_ws);
    check_gemm_f32_close(ref, C, N);
    XK_CHECK(tight_ws.allocated_bytes() <= 128 * 1024);
    if (XK_has_avx2_fma()) {
        XK_CHECK(p.explanation.budget_clamped);
    }
}

void test_c_abi() {
    const size_t M = 19, K = 23, N = 29;
    std::vector<float> A(M * K, 1.5f), B(K * N, -0.5f), C(M * N, 0.0f);
    int used = 0;
    XK_CHECK(nvxk_sgemm(A.data(), B.data(), C.data(), M, K, N, &used) == NVXK_OK);
    XK_CHECK(used >= 1);
    for (float v : C) {
        XK_CHECK(std::fabs(v - (-17.25f)) < 1e-4f);
    }

    // Error handling through C ABI (aliasing must return NVXK_ERR_INVALID_ARG)
    XK_CHECK(nvxk_sgemm(A.data(), B.data(), A.data(), 4, 4, 4, &used) == NVXK_ERR_INVALID_ARG);
    XK_CHECK(nvxk_last_error()[0] != '\0');

    // Double precision C ABI
    std::vector<double> Ad(M * K, 2.0), Bd(K * N, 0.25), Cd(M * N, 0.0);
    XK_CHECK(nvxk_dgemm(Ad.data(), Bd.data(), Cd.data(), M, K, N, &used) == NVXK_OK);
    for (double v : Cd) {
        XK_CHECK(std::fabs(v - 11.5) < 1e-12);
    }

    // Integer overflow through C ABI
    const int32_t big32 = std::numeric_limits<int32_t>::max();
    const int32_t ba[3] = {big32, big32, big32};
    const int32_t bb[3] = {big32, big32, big32};
    int64_t bc[1] = {0};
    XK_CHECK(nvxk_gemm_i32_i64(ba, bb, bc, 1, 3, 1) == NVXK_ERR_OVERFLOW);
}

void test_aliasing_rejection() {
    float buf[64] = {};
    float other[64] = {};
    XK_EXPECT_THROW(XK_gemm_naive(buf, other, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_ikj(other, buf, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_avx2(buf, other, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_blocked(other, buf, buf, 4, 4, 4, 8), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_omp(buf, other, buf, 8, 4, 4, 2), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm(buf, buf, buf, 4, 4, 4), std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_avx2(buf, other, buf + 4, 4, 4, 4), std::invalid_argument);

    int32_t ibuf[16] = {};
    XK_EXPECT_THROW(
        XK_gemm_i32_i64(ibuf, ibuf, reinterpret_cast<int64_t*>(ibuf), 2, 2, 2),
        std::invalid_argument);
}

void test_integer_gemm_and_overflow() {
    const int32_t ia[] = {100000, 100000};
    const int32_t ib[] = {100000, -100000, 100000, -100000};
    int64_t ic[2] = {};
    XK_gemm_i32_i64(ia, ib, ic, 1, 2, 2);
    XK_CHECK(ic[0] == INT64_C(20000000000));
    XK_CHECK(ic[1] == -INT64_C(20000000000));

    const int32_t big32 = std::numeric_limits<int32_t>::max();
    const int32_t big_a[3] = {big32, big32, big32};
    const int32_t big_b[3] = {big32, big32, big32};
    int64_t big_out[1] = {};
    XK_EXPECT_THROW(XK_gemm_i32_i64(big_a, big_b, big_out, 1, 3, 1),
                    std::overflow_error);

    const int16_t s16_a[] = {200, 200};
    const int16_t s16_b[] = {200, 200};
    int16_t s16_c[1] = {};
    XK_EXPECT_THROW(XK_gemm_naive(s16_a, s16_b, s16_c, 1, 2, 1), std::overflow_error);
    XK_EXPECT_THROW(XK_gemm_ikj(s16_a, s16_b, s16_c, 1, 2, 1), std::overflow_error);
}

void test_phase5_hardware_planner_workspace_profile() {
    const XK_HardwareInfo hw = XK_detect_hardware();
    XK_CHECK(hw.physical_cores >= 1);
    XK_CHECK(hw.logical_threads >= hw.physical_cores);
    XK_CHECK(hw.l1d_bytes >= 16 * 1024);
    XK_CHECK(hw.l2_bytes >= 64 * 1024);

    XK_HardwareProfile i7;
    i7.hw.vendor = "GenuineIntel";
    i7.hw.brand = "Intel(R) Core(TM) i7-7700 CPU @ 3.60GHz";
    i7.hw.physical_cores = 4;
    i7.hw.logical_threads = 8;
    i7.hw.l1d_bytes = 32 * 1024;
    i7.hw.l2_bytes = 256 * 1024;
    i7.hw.l3_bytes = 8 * 1024 * 1024;
    i7.hw.has_avx2 = true;
    i7.hw.has_fma = true;
    i7.calibrated = true;
    i7.peak_gflops_1t = 105.0;
    i7.mem_bandwidth_gbs = 28.0;
    i7.omp_fork_overhead_us = 60.0;
    i7.omp_barrier_overhead_us = 8.0;
    i7.smt_efficiency = 0.10;

    const XK_ExecutionPlan p128 = XK_plan_gemm(XK_WorkloadDesc(128, 128, 128), i7);
    XK_CHECK(p128.threads == 1);
    XK_CHECK(!p128.explanation.reason.empty());

    XK_WorkloadDesc thin(4, 1024, 1024);
    thin.mode = XK_ExecMode::Manual;
    thin.manual_threads = 4;
    const XK_ExecutionPlan p_thin = XK_plan_gemm(thin, i7);
    if (p_thin.threads > 1) {
        XK_CHECK(p_thin.axis == XK_ParallelAxis::AxisN);
    }

    XK_WorkloadDesc man(256, 256, 256);
    man.mode = XK_ExecMode::Manual;
    man.manual_threads = 1;
    man.manual_mc = 48;
    man.manual_kc = 128;
    man.manual_nc = 256;
    const XK_ExecutionPlan p_man = XK_plan_gemm(man, i7);
    XK_CHECK(p_man.threads == 1);
    XK_CHECK(p_man.mc == 48 && p_man.kc == 128 && p_man.nc == 256);

    XK_Workspace tight_ws(1024);
    XK_EXPECT_THROW(tight_ws.prepare_f32(1024, 1024, 2), std::length_error);
    tight_ws.release();
    XK_CHECK(tight_ws.allocated_bytes() == 0);

    const std::string tmp_path = "nvxk_test_profile.cfg";
    XK_CHECK(XK_save_hardware_profile(i7, tmp_path));
    XK_HardwareProfile loaded;
    XK_CHECK(XK_load_hardware_profile(tmp_path, loaded));
    XK_CHECK(loaded.hw.brand == i7.hw.brand);
    XK_CHECK(loaded.hw.physical_cores == 4);
    XK_CHECK(loaded.hw.l2_bytes == 256 * 1024);
    XK_CHECK(std::fabs(loaded.peak_gflops_1t - 105.0) < 1e-6);
    std::remove(tmp_path.c_str());

    const XK_HardwareProfile cal = XK_calibrate_hardware(100.0);
    XK_CHECK(cal.calibrated);
    XK_CHECK(cal.peak_gflops_1t > 0.0);
    XK_CHECK(cal.mem_bandwidth_gbs > 0.0);
}

void test_empty_and_null_checks() {
    float buf[16] = {};
    float other[16] = {};
    XK_gemm_avx2(static_cast<const float*>(nullptr), static_cast<const float*>(nullptr),
                 static_cast<float*>(nullptr), 0, 5, 7);
    XK_EXPECT_THROW(XK_gemm_avx2(static_cast<const float*>(nullptr), buf, other, 2, 2, 2),
                    std::invalid_argument);
    XK_EXPECT_THROW(XK_gemm_blocked(buf, buf, other, 2, 2, 2, 0), std::invalid_argument);
    const size_t huge = std::numeric_limits<size_t>::max() / 2 + 1;
    XK_EXPECT_THROW(XK_gemm_avx2(buf, buf, other, huge, 2, 2), std::length_error);
}


template <typename T>
void compute_blas_ref_f64(XK_Layout layout, XK_Transpose ta, XK_Transpose tb,
                          size_t M, size_t N, size_t K,
                          double alpha, const T* A, size_t lda,
                          const T* B, size_t ldb,
                          double beta, const std::vector<double>& C_init, size_t ldc,
                          std::vector<double>& C_ref) {
    C_ref = C_init;
    auto get_a = [&](size_t i, size_t k) -> double {
        if (layout == XK_Layout::RowMajor) {
            return (ta == XK_Transpose::NoTrans)
                       ? static_cast<double>(A[i * lda + k])
                       : static_cast<double>(A[k * lda + i]);
        } else {
            return (ta == XK_Transpose::NoTrans)
                       ? static_cast<double>(A[k * lda + i])
                       : static_cast<double>(A[i * lda + k]);
        }
    };
    auto get_b = [&](size_t k, size_t j) -> double {
        if (layout == XK_Layout::RowMajor) {
            return (tb == XK_Transpose::NoTrans)
                       ? static_cast<double>(B[k * ldb + j])
                       : static_cast<double>(B[j * ldb + k]);
        } else {
            return (tb == XK_Transpose::NoTrans)
                       ? static_cast<double>(B[j * ldb + k])
                       : static_cast<double>(B[k * ldb + j]);
        }
    };
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < N; ++j) {
            const size_t idx = (layout == XK_Layout::RowMajor) ? (i * ldc + j) : (j * ldc + i);
            double sum = 0.0;
            for (size_t k = 0; k < K; ++k) {
                sum += get_a(i, k) * get_b(k, j);
            }
            if (beta == 0.0) {
                C_ref[idx] = alpha * sum;
            } else {
                C_ref[idx] = alpha * sum + beta * C_init[idx];
            }
        }
    }
}

void test_generalized_blas_gemm() {
    std::mt19937 rng(20260301u);
    std::uniform_real_distribution<double> dist(-1.5, 1.5);

    struct Shape { size_t M, N, K; };
    const Shape shapes[] = {
        {1, 1, 1}, {3, 5, 7}, {17, 23, 19}, {65, 49, 73}
    };
    const XK_Layout layouts[] = {XK_Layout::RowMajor, XK_Layout::ColMajor};
    const XK_Transpose trans_opts[] = {XK_Transpose::NoTrans, XK_Transpose::Trans};

    for (const auto& s : shapes) {
        for (auto layout : layouts) {
            for (auto ta : trans_opts) {
                for (auto tb : trans_opts) {
                    const size_t a_rows = (layout == XK_Layout::RowMajor)
                                              ? (ta == XK_Transpose::NoTrans ? s.M : s.K)
                                              : (ta == XK_Transpose::NoTrans ? s.K : s.M);
                    const size_t a_cols = (layout == XK_Layout::RowMajor)
                                              ? (ta == XK_Transpose::NoTrans ? s.K : s.M)
                                              : (ta == XK_Transpose::NoTrans ? s.M : s.K);
                    const size_t b_rows = (layout == XK_Layout::RowMajor)
                                              ? (tb == XK_Transpose::NoTrans ? s.K : s.N)
                                              : (tb == XK_Transpose::NoTrans ? s.N : s.K);
                    const size_t b_cols = (layout == XK_Layout::RowMajor)
                                              ? (tb == XK_Transpose::NoTrans ? s.N : s.K)
                                              : (tb == XK_Transpose::NoTrans ? s.K : s.N);
                    const size_t c_rows = (layout == XK_Layout::RowMajor) ? s.M : s.N;
                    const size_t c_cols = (layout == XK_Layout::RowMajor) ? s.N : s.M;

                    const size_t lda = a_cols + 3;
                    const size_t ldb = b_cols + 5;
                    const size_t ldc = c_cols + 4;

                    std::vector<float> Af(a_rows * lda, 0.0f), Bf(b_rows * ldb, 0.0f);
                    std::vector<double> Ad(a_rows * lda, 0.0), Bd(b_rows * ldb, 0.0);
                    for (size_t r = 0; r < a_rows; ++r) {
                        for (size_t c = 0; c < a_cols; ++c) {
                            const double v = dist(rng);
                            Af[r * lda + c] = static_cast<float>(v);
                            Ad[r * lda + c] = v;
                        }
                    }
                    for (size_t r = 0; r < b_rows; ++r) {
                        for (size_t c = 0; c < b_cols; ++c) {
                            const double v = dist(rng);
                            Bf[r * ldb + c] = static_cast<float>(v);
                            Bd[r * ldb + c] = v;
                        }
                    }

                    // Case 1: alpha=2.25, beta=-0.75 (general accumulation)
                    std::vector<float> Cf(c_rows * ldc, 777.0f);
                    std::vector<double> Cd(c_rows * ldc, 777.0);
                    std::vector<double> C_init_f(c_rows * ldc, 777.0), C_init_d(c_rows * ldc, 777.0);
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const double v = dist(rng);
                            Cf[r * ldc + c] = static_cast<float>(v);
                            C_init_f[r * ldc + c] = static_cast<double>(Cf[r * ldc + c]);
                            Cd[r * ldc + c] = v;
                            C_init_d[r * ldc + c] = v;
                        }
                    }
                    std::vector<double> ref_f, ref_d;
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         2.25, Af.data(), lda, Bf.data(), ldb,
                                         -0.75, C_init_f, ldc, ref_f);
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         2.25, Ad.data(), lda, Bd.data(), ldb,
                                         -0.75, C_init_d, ldc, ref_d);

                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 2.25f, Af.data(), lda, Bf.data(), ldb,
                                 -0.75f, Cf.data(), ldc);
                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 2.25, Ad.data(), lda, Bd.data(), ldb,
                                 -0.75, Cd.data(), ldc);

                    // Check values & padding canary untouched
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const size_t idx = r * ldc + c;
                            const double tol_f = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) * std::max(1.0, std::fabs(ref_f[idx]));
                            XK_CHECK(std::isfinite(Cf[idx]));
                            XK_CHECK(std::fabs(static_cast<double>(Cf[idx]) - ref_f[idx]) <= tol_f);
                            const double tol_d = 1e-10 + 1e-12 * static_cast<double>(s.K) * std::max(1.0, std::fabs(ref_d[idx]));
                            XK_CHECK(std::isfinite(Cd[idx]));
                            XK_CHECK(std::fabs(Cd[idx] - ref_d[idx]) <= tol_d);
                        }
                        for (size_t c = c_cols; c < ldc; ++c) {
                            XK_CHECK(Cf[r * ldc + c] == 777.0f);
                            XK_CHECK(Cd[r * ldc + c] == 777.0);
                        }
                    }

                    // Case 2: NaN-safe beta == 0.0 (C pre-filled with NaN)
                    fill_nan(Cf);
                    compute_blas_ref_f64(layout, ta, tb, s.M, s.N, s.K,
                                         1.5, Af.data(), lda, Bf.data(), ldb,
                                         0.0, C_init_f, ldc, ref_f);
                    XK_gemm_blas(layout, ta, tb, s.M, s.N, s.K,
                                 1.5f, Af.data(), lda, Bf.data(), ldb,
                                 0.0f, Cf.data(), ldc);
                    for (size_t r = 0; r < c_rows; ++r) {
                        for (size_t c = 0; c < c_cols; ++c) {
                            const size_t idx = r * ldc + c;
                            XK_CHECK(std::isfinite(Cf[idx]));
                            const double tol_f = 1e-3 + (1e-4 + 1e-6 * static_cast<double>(s.K)) * std::max(1.0, std::fabs(ref_f[idx]));
                            XK_CHECK(std::fabs(static_cast<double>(Cf[idx]) - ref_f[idx]) <= tol_f);
                        }
                    }
                }
            }
        }
    }

    // Case 3: alpha == 0 with beta == 0 (NaN-safe zero) and alpha == 0 with beta == 3.0
    std::vector<float> C_nan(12, std::numeric_limits<float>::quiet_NaN());
    XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                 3, 4, 5, 0.0f, nullptr, 5, nullptr, 4, 0.0f, C_nan.data(), 4);
    for (float v : C_nan) XK_CHECK(v == 0.0f);

    std::vector<float> C_scale(12, 2.5f);
    XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                 3, 4, 5, 0.0f, nullptr, 5, nullptr, 4, 3.0f, C_scale.data(), 4);
    for (float v : C_scale) XK_CHECK(std::fabs(v - 7.5f) < 1e-6f);

    // Case 4: Invalid leading dimensions throw std::invalid_argument
    std::vector<float> dummy(16, 1.0f);
    XK_EXPECT_THROW(
        XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                     4, 4, 4, 1.0f, dummy.data(), 3, dummy.data(), 4, 0.0f, dummy.data(), 4),
        std::invalid_argument);
}

void test_c_abi_v3() {
    XK_CHECK(nvxk_version_major() == NVXK_VERSION_MAJOR);
    XK_CHECK(nvxk_version_minor() == NVXK_VERSION_MINOR);
    XK_CHECK(nvxk_version_patch() == NVXK_VERSION_PATCH);
    XK_CHECK(std::string(nvxk_version_string()) == "5.0.0");

    nvxk_hw_info_t hw;
    XK_CHECK(nvxk_get_hw_info(&hw) == NVXK_OK);
    XK_CHECK(hw.physical_cores >= 1);
    XK_CHECK(hw.logical_threads >= hw.physical_cores);
    XK_CHECK(nvxk_get_hw_info(nullptr) == NVXK_ERR_INVALID_ARG);

    // Generalized C ABI sgemm_ex & dgemm_ex with TransB and alpha/beta
    const size_t M = 11, N = 13, K = 9;
    std::vector<float> Af(M * K, 1.0f), Bf(N * K, 2.0f), Cf(M * N, 5.0f);
    int t_used = 0;
    XK_CHECK(nvxk_sgemm_ex(NVXK_ROW_MAJOR, NVXK_NO_TRANS, NVXK_TRANS,
                           M, N, K, 0.5f, Af.data(), K, Bf.data(), K,
                           2.0f, Cf.data(), N, 0, &t_used) == NVXK_OK);
    XK_CHECK(t_used >= 1);
    // Expected: 0.5 * (9 * 1 * 2) + 2.0 * 5.0 = 9.0 + 10.0 = 19.0
    for (float v : Cf) XK_CHECK(std::fabs(v - 19.0f) < 1e-4f);

    std::vector<double> Ad(M * K, 1.0), Bd(N * K, 2.0), Cd(M * N, 5.0);
    XK_CHECK(nvxk_dgemm_ex(NVXK_ROW_MAJOR, NVXK_NO_TRANS, NVXK_TRANS,
                           M, N, K, 0.5, Ad.data(), K, Bd.data(), K,
                           2.0, Cd.data(), N, 1, &t_used) == NVXK_OK);
    for (double v : Cd) XK_CHECK(std::fabs(v - 19.0) < 1e-11);

    // Invalid enum returns NVXK_ERR_INVALID_ARG
    XK_CHECK(nvxk_sgemm_ex(99, NVXK_NO_TRANS, NVXK_NO_TRANS,
                           M, N, K, 1.0f, Af.data(), K, Bf.data(), N,
                           0.0f, Cf.data(), N, 0, nullptr) == NVXK_ERR_INVALID_ARG);
    XK_CHECK(std::string(nvxk_last_error()).size() > 0);
}

void test_randomized_stress() {
    std::mt19937 rng(987654u);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
    for (int iter = 0; iter < 15; ++iter) {
        const size_t M = 1 + (rng() % 47);
        const size_t K = 1 + (rng() % 53);
        const size_t N = 1 + (rng() % 49);
        std::vector<float> A(M * K), B(K * N), C(M * N);
        for (float& x : A) x = dist(rng);
        for (float& x : B) x = dist(rng);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);
        fill_nan(C);
        XK_gemm(A.data(), B.data(), C.data(), M, K, N);
        check_gemm_f32_close(ref, C, K, 1.5);
    }
}

int main() {
#if defined(_OPENMP)
    omp_set_dynamic(0);
#endif
    const size_t vector_sizes[] = {0, 1, 3, 4, 7, 8, 9, 17, 257};
    test_vector_add<float>(vector_sizes, sizeof(vector_sizes) / sizeof(vector_sizes[0]));
    test_vector_add<double>(vector_sizes, sizeof(vector_sizes) / sizeof(vector_sizes[0]));

    test_odd_and_large_k_gemm_f32();
    test_odd_and_large_k_gemm_f64();
    test_thin_m_streaming_and_n_axis();
    test_differential_randomized_shapes();
    test_graceful_memory_budget_clamping();
    test_c_abi();
    test_aliasing_rejection();
    test_integer_gemm_and_overflow();
    test_phase5_hardware_planner_workspace_profile();
    test_empty_and_null_checks();

    // Regression C2: XK_Workspace watermark must never exceed budget across alternating shapes
    {
        XK_Workspace ws(128 * 1024);
        ws.prepare_f32(25 * 1024, 5 * 1024, 1);  // B=100 KiB, A=20 KiB -> 120 KiB
        XK_CHECK(ws.allocated_bytes() <= 128 * 1024);
        ws.prepare_f32(5 * 1024, 25 * 1024, 1);  // B=20 KiB, A=100 KiB -> must reallocate, not 200 KiB
        XK_CHECK(ws.allocated_bytes() <= 128 * 1024);
    }

    // Regression C3 & L2: Ultra-tight budgets (including Manual overrides) degrade gracefully without throwing
    {
        const size_t M = 64, K = 64, N = 64;
        std::vector<float> A(M * K, 0.5f), B(K * N, 0.25f), C(M * N, 0.0f);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);

        // 16 KiB budget with Manual 2T & oversized manual blocks -> must clamp & succeed
        XK_Workspace ws16(16 * 1024);
        XK_WorkloadDesc wd(M, K, N);
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = 2;
        wd.manual_mc = 120;
        wd.manual_kc = 256;
        wd.manual_nc = 1024;
        fill_nan(C);
        XK_ExecutionPlan p16 = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws16);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(ws16.allocated_bytes() <= 16 * 1024);
        if (XK_has_avx2_fma()) XK_CHECK(p16.explanation.budget_clamped);

        // Extreme 64-byte budget -> must degrade to ScalarIkj (0 workspace) without throwing
        XK_Workspace ws_tiny(64);
        wd.mode = XK_ExecMode::Auto;
        fill_nan(C);
        XK_ExecutionPlan p_tiny = XK_gemm_ex(A.data(), B.data(), C.data(), wd, &ws_tiny);
        check_gemm_f32_close(ref, C, K);
        XK_CHECK(p_tiny.kernel == XK_KernelKind::ScalarIkj);
        XK_CHECK(ws_tiny.allocated_bytes() == 0);
    }

    // Regression C6: XK_gemm_blocked with large block_size must not throw length_error
    {
        const size_t M = 32, K = 32, N = 32;
        std::vector<float> A(M * K, 0.5f), B(K * N, 0.5f), C(M * N, 0.0f);
        std::vector<double> ref;
        compute_ref_f64(A, B, ref, M, K, N);
        XK_gemm_blocked(A.data(), B.data(), C.data(), M, K, N, 8192);
        check_gemm_f32_close(ref, C, K);
    }

    // Regression L1: XK_load_hardware_profile must reject corrupted/invalid profile values
    {
        const std::string bad_path = "nvxk_bad_profile.cfg";
        {
            std::ofstream out(bad_path.c_str());
            out << "nvxk_profile_version=1\n"
                << "physical_cores=-2\n"
                << "logical_threads=0\n"
                << "l1d_bytes=0\n"
                << "peak_gflops_1t=nan\n";
        }
        XK_HardwareProfile loaded;
        XK_CHECK(!XK_load_hardware_profile(bad_path, loaded));
        std::remove(bad_path.c_str());
    }

    // Wave 1 Regressions (CRIT-01, CRIT-03, MED-05, MED-10)
    {
        // 1. Avx2ThinN differential check (N=4 and N=3)
        for (size_t N : {size_t(4), size_t(3)}) {
            const size_t M = 128, K = 96;
            std::vector<float> A(M * K), B(K * N), C(M * N, 0.0f);
            for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>((i * 17) % 29 - 14) * 0.1f;
            for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>((i * 13) % 23 - 11) * 0.1f;
            std::vector<double> ref;
            compute_ref_f64(A, B, ref, M, K, N);
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Auto;
            int used_t = 0;
            XK_ExecutionPlan p = XK_gemm_ex(A.data(), B.data(), C.data(), wd, nullptr, nullptr, &used_t);
            XK_CHECK(used_t >= 1);
            if (XK_has_avx2_fma()) XK_CHECK(p.kernel == XK_KernelKind::Avx2ThinN);
            check_gemm_f32_close(ref, C, K);
        }

        // 2. CRIT-01: XK_gemm_blas AxisN (f32 & f64) with thin M and wide N
        {
            const size_t M = 4, K = 64, N = 256;
            std::vector<float> A(M * K), B(K * N), C(M * N, 0.25f), Cref(M * N, 0.25f);
            for (size_t i = 0; i < M * K; ++i) A[i] = static_cast<float>((i % 19) - 9) * 0.1f;
            for (size_t i = 0; i < K * N; ++i) B[i] = static_cast<float>((i % 17) - 8) * 0.1f;
            for (size_t i = 0; i < M; ++i) {
                for (size_t j = 0; j < N; ++j) {
                    double s = 0.0;
                    for (size_t k = 0; k < K; ++k) s += static_cast<double>(A[i * K + k]) * B[k * N + j];
                    Cref[i * N + j] = static_cast<float>(1.5 * s + 0.5 * Cref[i * N + j]);
                }
            }
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = 4;
            wd.manual_axis = XK_ParallelAxis::AxisN;
            int used_t = 0;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         M, N, K, 1.5f, A.data(), K, B.data(), N, 0.5f, C.data(), N,
                         &wd, nullptr, nullptr, &used_t);
            for (size_t i = 0; i < M * N; ++i) {
                XK_CHECK(std::fabs(C[i] - Cref[i]) <= 1e-4f * (1.0f + std::fabs(Cref[i])));
            }
        }

        // 3. CRIT-03: XK_gemm_blas Thin-M under tight 64 KiB budget must not throw
        {
            const size_t M = 4, K = 512, N = 512;
            std::vector<float> A(M * K, 0.2f), B(K * N, 0.3f), C(M * N, 1.0f);
            XK_Workspace ws(64 * 1024);
            XK_WorkloadDesc wd(M, K, N);
            wd.mode = XK_ExecMode::Auto;
            wd.memory_budget_bytes = 64 * 1024;
            int used_t = 0;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         M, N, K, 2.0f, A.data(), K, B.data(), N, 1.0f, C.data(), N,
                         &wd, &ws, nullptr, &used_t);
            XK_CHECK(ws.allocated_bytes() <= 64 * 1024);
            XK_CHECK(std::fabs(C[0] - (2.0f * 512.0f * 0.06f + 1.0f)) < 1e-2f);
        }

        // 4. MED-05: XK_gemm_blas early return sets actual_thread_count = 1
        {
            std::vector<float> C(16, 2.0f);
            int used_t = -1;
            XK_gemm_blas(XK_Layout::RowMajor, XK_Transpose::NoTrans, XK_Transpose::NoTrans,
                         4, 4, 0, 1.0f, nullptr, 1, nullptr, 4, 0.0f, C.data(), 4,
                         nullptr, nullptr, nullptr, &used_t);
            XK_CHECK(used_t == 1);
            XK_CHECK(C[0] == 0.0f);
        }
    }

    test_generalized_blas_gemm();
    test_c_abi_v3();
    test_randomized_stress();
    std::cout << "[PASS] All NVXK unit, differential, C ABI, and hardening tests succeeded.\n";
    return EXIT_SUCCESS;
}
````

## File: tests/unified_integration_test.cpp
````cpp
#include <cassert>
#include <nvxk/unified.hpp>

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

int g_failures = 0;

void expect_true(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << "\n";
        ++g_failures;
    }
}

void test_topology_and_numa_alloc() {
    const auto& topo = nvxk::topology::cached_topology();
    const XK_HardwareInfo hw = XK_detect_hardware();
    expect_true(topo.physical_cores >= 1, "topology: physical_cores >= 1");
    expect_true(topo.logical_pus >= topo.physical_cores, "topology: logical_pus >= physical_cores");
    expect_true(topo.numa_nodes >= 1, "topology: numa_nodes >= 1");
    expect_true(topo.l1d_bytes >= 4096, "topology: l1d_bytes >= 4 KiB");
    expect_true(topo.l2_bytes >= topo.l1d_bytes, "topology: l2_bytes >= l1d_bytes");
    expect_true(hw.physical_cores == topo.physical_cores, "topology: XK_detect_hardware synced with topology physical_cores");
    expect_true(hw.l1d_bytes == topo.l1d_bytes, "topology: XK_detect_hardware synced with topology l1d_bytes");

#if defined(NVXK_ENABLE_HWLOC)
    expect_true(topo.hwloc_compiled && topo.hwloc_active, "topology: hwloc active when compiled in");
#endif
    expect_true(!nvxk::topology::pin_current_thread_to_core(-1), "topology: negative core_index returns false");
    (void)nvxk::topology::pin_openmp_team(topo.physical_cores);

    // NUMA-aware 64-byte aligned allocation test
    void* buf = nvxk::topology::alloc_numa_aligned(4096, 64, 0);
    expect_true(buf != nullptr, "topology: alloc_numa_aligned returned non-null");
    expect_true((reinterpret_cast<uintptr_t>(buf) % 64) == 0, "topology: alloc_numa_aligned 64-byte aligned");
    static_cast<float*>(buf)[0] = 42.0f;
    static_cast<float*>(buf)[1023] = -7.0f;
    nvxk::topology::free_numa_aligned(buf, 4096);

    std::cout << "[OK] Topology, XK_detect_hardware sync, OpenMP pinning & NUMA alloc ("
              << topo.backend_name << ", cores=" << topo.physical_cores
              << ", L1d=" << topo.l1d_bytes / 1024 << "KiB)\n";
}

void test_highway_simd_v5_equivalence() {
    const auto info = nvxk::simd::query_info();
#if defined(NVXK_ENABLE_HIGHWAY)
    expect_true(info.highway_compiled && info.highway_active, "simd: Highway active when compiled in");
    expect_true(info.lanes_f32 >= 1 && info.lanes_f64 >= 1, "simd: valid lane widths");
#endif

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist_f(-3.0f, 3.0f);
    std::uniform_real_distribution<double> dist_d(-3.0, 3.0);

    const std::vector<size_t> sizes = {0, 1, 3, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 127, 257, 1025};
    for (size_t n : sizes) {
        const size_t pad = 3;
        std::vector<float> a(n + pad), b(n + pad), c_ref(n + pad, 0.0f), c_hwy(n + pad, 0.0f);
        std::vector<float> gamma(n + pad, 1.25f), beta(n + pad, -0.5f);
        for (size_t i = 0; i < n + pad; ++i) { a[i] = dist_f(rng); b[i] = dist_f(rng); }

        const float* pa = a.data() + 1;
        const float* pb = b.data() + 2;
        float* pr = c_ref.data() + 1;
        float* ph = c_hwy.data() + 1;

        nvxk::simd::vec_add(pa, pb, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_add(pa, pb, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) expect_true(std::abs(pr[i] - ph[i]) <= 1e-6f, "simd: vec_add f32");

        nvxk::simd::vec_sub(pa, pb, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_sub(pa, pb, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) expect_true(std::abs(pr[i] - ph[i]) <= 1e-6f, "simd: vec_sub f32");

        nvxk::simd::vec_mul(pa, pb, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_mul(pa, pb, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) expect_true(std::abs(pr[i] - ph[i]) <= 1e-5f, "simd: vec_mul f32");

        nvxk::simd::vec_exp(pa, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_exp(pa, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) {
            expect_true(std::abs(pr[i] - ph[i]) <= 1e-4f * std::max(1.0f, std::abs(pr[i])), "simd: vec_exp f32");
        }

        nvxk::simd::vec_sigmoid(pa, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_sigmoid(pa, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) {
            expect_true(std::abs(pr[i] - ph[i]) <= 1e-5f, "simd: vec_sigmoid f32");
        }

        nvxk::simd::gelu_approx(pa, pr, n, nvxk::BackendKind::Scalar);
        nvxk::simd::gelu_approx(pa, ph, n, nvxk::BackendKind::Highway);
        for (size_t i = 0; i < n; ++i) {
            expect_true(std::abs(pr[i] - ph[i]) <= 1e-4f * std::max(1.0f, std::abs(pr[i])), "simd: gelu_approx f32");
        }

        if (n > 0) {
            nvxk::simd::softmax(pa, pr, n, nvxk::BackendKind::Scalar);
            nvxk::simd::softmax(pa, ph, n, nvxk::BackendKind::Highway);
            double sm_sum = 0.0;
            for (size_t i = 0; i < n; ++i) {
                expect_true(std::abs(pr[i] - ph[i]) <= 1e-5f, "simd: softmax f32");
                sm_sum += ph[i];
            }
            expect_true(std::abs(sm_sum - 1.0) <= 1e-4, "simd: softmax sums to 1");

            nvxk::simd::layernorm(pa, pr, n, 1e-5f, gamma.data() + 1, beta.data() + 1, nvxk::BackendKind::Scalar);
            nvxk::simd::layernorm(pa, ph, n, 1e-5f, gamma.data() + 1, beta.data() + 1, nvxk::BackendKind::Highway);
            for (size_t i = 0; i < n; ++i) {
                expect_true(std::abs(pr[i] - ph[i]) <= 1e-4f * std::max(1.0f, std::abs(pr[i])), "simd: layernorm f32");
            }
        }

        const float d_ref = nvxk::simd::dot(pa, pb, n, nvxk::BackendKind::Scalar);
        const float d_hwy = nvxk::simd::dot(pa, pb, n, nvxk::BackendKind::Highway);
        expect_true(std::abs(d_ref - d_hwy) <= 1e-3f * std::max(1.0f, std::abs(d_ref)), "simd: dot f32");

        std::vector<double> ad(n), bd(n);
        for (size_t i = 0; i < n; ++i) { ad[i] = dist_d(rng); bd[i] = dist_d(rng); }
        const double dd_ref = nvxk::simd::dot(ad.data(), bd.data(), n, nvxk::BackendKind::Scalar);
        const double dd_hwy = nvxk::simd::dot(ad.data(), bd.data(), n, nvxk::BackendKind::Highway);
        expect_true(std::abs(dd_ref - dd_hwy) <= 1e-11 * std::max(1.0, std::abs(dd_ref)), "simd: dot f64");
    }

    // Native AVX2 elementwise Auto routing must preserve exact add/sub/mul equivalence.
    {
        nvxk::RuntimeConfig saved = nvxk::get_runtime_config();
        nvxk::RuntimeConfig auto_cfg = saved;
        auto_cfg.vector_backend = nvxk::BackendKind::Auto;
        nvxk::set_runtime_config(auto_cfg);

        const size_t n = 4096;
        std::vector<float> a(n, 1.25f), b(n, -0.5f);
        std::vector<float> c_add_auto(n), c_add_scalar(n);
        std::vector<float> c_sub_auto(n), c_sub_scalar(n);
        std::vector<float> c_mul_auto(n), c_mul_scalar(n);
        nvxk::simd::vec_add(a.data(), b.data(), c_add_auto.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_sub(a.data(), b.data(), c_sub_auto.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_mul(a.data(), b.data(), c_mul_auto.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_add(a.data(), b.data(), c_add_scalar.data(), n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_sub(a.data(), b.data(), c_sub_scalar.data(), n, nvxk::BackendKind::Scalar);
        nvxk::simd::vec_mul(a.data(), b.data(), c_mul_scalar.data(), n, nvxk::BackendKind::Scalar);
        for (size_t i = 0; i < n; ++i) {
            expect_true(c_add_auto[i] == c_add_scalar[i], "simd: native add exact equivalence");
            expect_true(c_sub_auto[i] == c_sub_scalar[i], "simd: native sub exact equivalence");
            expect_true(c_mul_auto[i] == c_mul_scalar[i], "simd: native mul exact equivalence");
        }
        nvxk::set_runtime_config(saved);
    }

    // Runtime Scalar override must take precedence over Auto native AVX2 routing.
    {
        nvxk::RuntimeConfig saved = nvxk::get_runtime_config();
        nvxk::RuntimeConfig scalar_cfg = saved;
        scalar_cfg.vector_backend = nvxk::BackendKind::Scalar;
        nvxk::set_runtime_config(scalar_cfg);

        const size_t n = 4096;
        std::vector<float> a(n, 1.25f), b(n, -0.5f), c_auto(n), c_scalar(n);
        nvxk::simd::vec_add(a.data(), b.data(), c_auto.data(), n, nvxk::BackendKind::Auto);
        nvxk::simd::vec_add(a.data(), b.data(), c_scalar.data(), n, nvxk::BackendKind::Scalar);
        for (size_t i = 0; i < n; ++i) {
            expect_true(c_auto[i] == c_scalar[i], "simd: Scalar runtime override suppresses native vec_add");
        }
        nvxk::set_runtime_config(saved);
    }

    // Parallel GEMV test (M >= 64, M*K >= 65536)
    const size_t M = 131, K = 521;
    std::vector<float> A(M * K), x(K), y_ref(M, 0.5f), y_hwy(M, 0.5f);
    for (auto& v : A) v = dist_f(rng);
    for (auto& v : x) v = dist_f(rng);
    nvxk::simd::gemv(M, K, 1.5f, A.data(), K, x.data(), -0.25f, y_ref.data(), nvxk::BackendKind::Scalar);
    nvxk::simd::gemv(M, K, 1.5f, A.data(), K, x.data(), -0.25f, y_hwy.data(), nvxk::BackendKind::Highway);
    for (size_t i = 0; i < M; ++i) {
        expect_true(std::abs(y_ref[i] - y_hwy[i]) <= 1e-3f * std::max(1.0f, std::abs(y_ref[i])), "simd: parallel gemv f32");
    }

    std::cout << "[OK] Highway v5 SIMD tests (add/sub/mul/exp/sigmoid/gelu/softmax/layernorm/dot/gemv on "
              << info.active_target << ", f32_lanes=" << info.lanes_f32 << ")\n";
}

void test_blas_and_dispatcher() {
    std::mt19937 rng(123);
    std::uniform_real_distribution<float> dist_f(-2.0f, 2.0f);
    std::uniform_real_distribution<double> dist_d(-2.0, 2.0);

    struct Shape { size_t M, K, N; };
    const std::vector<Shape> shapes = {{1, 1, 1}, {3, 29, 37}, {32, 32, 32}, {65, 71, 59}, {128, 96, 112}};
    for (const auto& s : shapes) {
        std::vector<float> A(s.M * s.K), B(s.K * s.N), C_ref(s.M * s.N), C_auto(s.M * s.N);
        for (auto& v : A) v = dist_f(rng);
        for (auto& v : B) v = dist_f(rng);
        std::fill(C_ref.begin(), C_ref.end(), std::numeric_limits<float>::quiet_NaN());
        std::fill(C_auto.begin(), C_auto.end(), std::numeric_limits<float>::quiet_NaN());

        nvxk::RuntimeConfig sc; sc.gemm_backend = nvxk::BackendKind::Scalar;
        nvxk::dispatch::gemm(A.data(), B.data(), C_ref.data(), s.M, s.K, s.N, &sc);
        nvxk::dispatch::gemm(A.data(), B.data(), C_auto.data(), s.M, s.K, s.N, nullptr);

        for (size_t i = 0; i < C_ref.size(); ++i) {
            expect_true(!std::isnan(C_auto[i]), "dispatcher: beta==0 NaN-safe");
            const double diff = std::abs(double(C_auto[i]) - double(C_ref[i]));
            expect_true(diff <= 1e-4 * std::max(1.0, std::abs(double(C_ref[i]))), "dispatcher: GEMM f32 equivalence");
        }
    }

    // Calibrate BLIS crossover (safe no-op returning threshold when BLIS not linked)
    const double th = nvxk::dispatch::calibrate_blis_crossover();
    expect_true(th > 0.0, "dispatcher: calibrate_blis_crossover returns positive threshold");

    // SYRK & TRSM
    {
        const size_t N = 16, K = 12;
        std::vector<double> A(N * K), C(N * N, 0.0);
        for (auto& v : A) v = dist_d(rng);
        nvxk::blas::syrk_f64(false, XK_Transpose::NoTrans, N, K, 1.0, A.data(), K, 0.0, C.data(), N);
        for (size_t i = 0; i < N; ++i)
            for (size_t j = 0; j <= i; ++j) {
                double ref = 0.0;
                for (size_t k = 0; k < K; ++k) ref += A[i * K + k] * A[j * K + k];
                expect_true(std::abs(C[i * N + j] - ref) <= 1e-11, "blas: syrk_f64");
            }
    }
    {
        const size_t M = 12, N = 8;
        std::vector<double> L(M * M, 0.0), B_orig(M * N), X(M * N);
        for (size_t i = 0; i < M; ++i) {
            for (size_t j = 0; j < i; ++j) L[i * M + j] = dist_d(rng) * 0.2;
            L[i * M + i] = 2.5 + static_cast<double>(i) * 0.1;
        }
        for (size_t i = 0; i < M * N; ++i) B_orig[i] = X[i] = dist_d(rng);
        nvxk::blas::trsm_lower_left_f64(false, M, N, 1.5, L.data(), M, X.data(), N);
        for (size_t i = 0; i < M; ++i)
            for (size_t j = 0; j < N; ++j) {
                double lhs = 0.0;
                for (size_t k = 0; k <= i; ++k) lhs += L[i * M + k] * X[k * N + j];
                expect_true(std::abs(lhs - 1.5 * B_orig[i * N + j]) <= 1e-11, "blas: trsm_f64");
            }
    }
    std::cout << "[OK] Dispatcher, BLIS crossover hook, SYRK & TRSM tests passed\n";
}

void test_concurrency() {
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([t]() {
            const size_t N = 48;
            std::vector<float> A(N * N, 1.0f + 0.1f * t), B(N * N, 0.5f), C(N * N, 0.0f);
            nvxk::RuntimeConfig cfg; cfg.max_threads = 1;
            nvxk::dispatch::gemm(A.data(), B.data(), C.data(), N, N, N, &cfg);
            const float expected = static_cast<float>(N) * (1.0f + 0.1f * t) * 0.5f;
            expect_true(std::abs(C[0] - expected) <= 1e-3f, "concurrency: GEMM");
            std::vector<float> y(N * N);
            nvxk::simd::gelu_approx(A.data(), y.data(), N * N);
            expect_true(y[0] > 0.0f, "concurrency: Highway GELU");
        });
    }
    for (auto& th : threads) th.join();
    std::cout << "[OK] Concurrency & thread-safety test passed\n";
}

}  // namespace

int main() {
    test_topology_and_numa_alloc();
    test_highway_simd_v5_equivalence();
    test_blas_and_dispatcher();
    test_concurrency();
    if (g_failures > 0) {
        std::cerr << "[FAIL] Total failures: " << g_failures << "\n";
        return 1;
    }
    
    // Regression 4 (MED-12): LayerNormF32 with constant input and eps=0 must be finite 0 (no NaN)
    {
        std::vector<float> x(256, 5.0f), y(256, -1.0f);
        nvxk::simd::layernorm(x.data(), y.data(), x.size(), 0.0f, nullptr, nullptr, nvxk::BackendKind::Auto);
        for (float v : y) {
            assert(std::isfinite(v) && std::fabs(v) < 1e-6f);
            (void)v;
        }
    }

    // Regression 5 (W3.3): Zero-Pack Thin-N (128x128x4) matches scalar reference with 0 workspace
    {
        const size_t M = 128, K = 128, N = 4;
        std::vector<float> A(M * K), B(K * N), C(M * N, 0.0f), Cref(M * N, 0.0f);
        for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<float>((i % 17) - 8) * 0.125f;
        for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<float>((i % 13) - 6) * 0.125f;
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        XK_ExecutionPlan plan = XK_gemm_ex(A.data(), B.data(), C.data(), wd);
        assert(plan.required_workspace_bytes == 0);
        XK_gemm_ikj(A.data(), B.data(), Cref.data(), M, K, N);
        for (size_t i = 0; i < C.size(); ++i) {
            assert(std::fabs(C[i] - Cref[i]) < 1e-3f);
        }
    }

    // Regression 6 (ALG-01): Softmax with all -Inf or +Inf must never produce NaN
    {
        std::vector<float> neg_inf(64, -std::numeric_limits<float>::infinity());
        std::vector<float> y(64, -1.0f);
        nvxk::simd::softmax(neg_inf.data(), y.data(), neg_inf.size(), nvxk::BackendKind::Auto);
        for (float v : y) {
            assert(std::isfinite(v) && v == 0.0f);
            (void)v;
        }
        std::vector<float> pos_inf(8, 0.0f);
        pos_inf[1] = std::numeric_limits<float>::infinity();
        pos_inf[5] = std::numeric_limits<float>::infinity();
        std::vector<float> y2(8, -1.0f);
        nvxk::simd::softmax(pos_inf.data(), y2.data(), pos_inf.size(), nvxk::BackendKind::Auto);
        for (size_t i = 0; i < y2.size(); ++i) {
            assert(std::isfinite(y2[i]));
            const float exp_v = (i == 1 || i == 5) ? 0.5f : 0.0f;
            assert(std::fabs(y2[i] - exp_v) < 1e-6f);
            (void)exp_v;
        }
    }

    // Regression 7 (ALG-02): LayerNorm with large amplitudes (>1e19f) must remain finite
    {
        std::vector<float> big(64);
        for (size_t i = 0; i < big.size(); ++i) big[i] = (i % 2 == 0) ? 1e20f : -1e20f;
        std::vector<float> y(64, 0.0f);
        nvxk::simd::layernorm(big.data(), y.data(), big.size(), 1e-5f, nullptr, nullptr, nvxk::BackendKind::Auto);
        for (size_t i = 0; i < y.size(); ++i) {
            assert(std::isfinite(y[i]));
            const float expected = (i % 2 == 0) ? 1.0f : -1.0f;
            assert(std::fabs(y[i] - expected) < 1e-3f);
            (void)expected;
        }
    }

    // Regression 8 (CPP-02 + PERF-02 + ALG-03): FP64 prefer_asm_kernel toggle & edge maskload/maskstore
    {
        const size_t M = 19, K = 25, N = 15;
        std::vector<double> A(M * K), B(K * N), C_intr(M * N, 0.0), C_asm(M * N, 0.0), C_ref(M * N, 0.0);
        for (size_t i = 0; i < A.size(); ++i) A[i] = static_cast<double>((i % 11) - 5) * 0.25;
        for (size_t i = 0; i < B.size(); ++i) B[i] = static_cast<double>((i % 7) - 3) * 0.25;
        XK_gemm_ikj(A.data(), B.data(), C_ref.data(), M, K, N);

        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1;
        wd.prefer_asm_kernel = false;
        XK_gemm_f64_ex(A.data(), B.data(), C_intr.data(), wd);
        wd.prefer_asm_kernel = true;
        XK_gemm_f64_ex(A.data(), B.data(), C_asm.data(), wd);

        for (size_t i = 0; i < M * N; ++i) {
            assert(std::fabs(C_intr[i] - C_ref[i]) < 1e-10);
            assert(std::fabs(C_asm[i] - C_ref[i]) < 1e-10);
        }
        // Version unification check (strict NVXK V5.0.0)
        assert(std::string(XK_version_string()) == "5.0.0");
    }

    std::cout << "[PASS] All NVXK v5 Unified Computing Engine integration & numerical tests succeeded.\n";
    return 0;
}
````

## File: tests/workbench_test.cpp
````cpp
#include <cstdio>
#include <fstream>
#include <cassert>
#include "../adapters/core_adapter/nvxk_adapter.hpp"
#include "../benchmark/insights/insights_engine.hpp"
#include "../benchmark/reports/report_exporter.hpp"
#include "../benchmark/runner/workbench_engine.hpp"
#include "../diagnostics/cpu/cpu_diagnostics.hpp"
#include "../ui/server/http_server.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#define WB_CHECK(cond)                                                     \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__          \
                      << " — Check failed: " << #cond << "\n";             \
            std::exit(EXIT_FAILURE);                                       \
        }                                                                  \
    } while (0)

int main() {
    using namespace nvxk_wb;

    // 1. Test Backend Registry (only real NVXK backends)
    auto backends = list_implemented_backends();
    WB_CHECK(backends.size() >= 6);
    bool saw_auto_asm = false, saw_ikj = false;
    for (const auto& b : backends) {
        if (b.id == "auto_asm") saw_auto_asm = true;
        if (b.id == "ikj") saw_ikj = true;
    }
    WB_CHECK(saw_auto_asm && saw_ikj);

    // 2. Test 5-Stage ISA Matrix & Diagnostics
    auto diag = collect_diagnostics_report();
    WB_CHECK(diag.profile.hw.physical_cores >= 1);
    WB_CHECK(diag.profile.hw.logical_threads >= diag.profile.hw.physical_cores);
    WB_CHECK(diag.isa_matrix.size() >= 5);
    WB_CHECK(!diag.telemetry.hw_counters_available); // Must truthfully report unavailable

    // 3. Test Plan Inspection & Input Validation
    XK_ExecutionPlan plan;
    std::string err;
    WB_CHECK(!inspect_gemm_plan(0, 64, 64, "f32", "auto_asm", 2, 0, plan, err));
    WB_CHECK(inspect_gemm_plan(4, 256, 256, "f32", "auto_asm", 2, 0, plan, err));
    if (XK_has_avx2_fma()) {
        WB_CHECK(plan.kernel == XK_KernelKind::Avx2ThinM);
        WB_CHECK(plan.required_workspace_bytes == 0);
    }

    // 4. Test Matrix Lab (exact small 2x2 custom matrices + validation)
    WorkbenchEngine engine;
    std::vector<double> A = {1, 2, 3, 4};
    std::vector<double> B = {5, 6, 7, 8};
    auto mres = engine.run_matrix_lab("gemm", "f32", "auto_asm", 2, 2, 2, 1, 64 * 1024 * 1024, 42, true, &A, &B);
    WB_CHECK(mres.success);
    WB_CHECK(mres.c_preview.size() == 4);
    WB_CHECK(std::fabs(mres.c_preview[0] - 19.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[1] - 22.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[2] - 43.0) < 1e-4);
    WB_CHECK(std::fabs(mres.c_preview[3] - 50.0) < 1e-4);
    WB_CHECK(mres.validation.executed && mres.validation.passed);

    // 5. Test Vector Add & i32->i64 in Matrix Lab
    auto vres = engine.run_matrix_lab("vector_add", "f32", "avx2", 32, 1, 32, 1, 0, 42, true);
    WB_CHECK(vres.success && vres.validation.passed);
    auto ires = engine.run_matrix_lab("gemm", "i32_i64", "ikj", 8, 8, 8, 1, 0, 42, true);
    WB_CHECK(ires.success && ires.validation.passed);

    // 6. Test Async Benchmark Runner + Thread Scaling Sweep + Concurrency Guard + Insights + Reports
    BenchmarkConfig cfg;
    cfg.M = 128; cfg.K = 128; cfg.N = 128;
    cfg.precision = "f32";
    cfg.backends = {"ikj", "avx2", "auto_asm"};
    cfg.thread_counts = {1, 2};
    cfg.runs = 3;
    cfg.measurement_mode = true;
    cfg.run_validation = true;
    WB_CHECK(engine.start_benchmark(cfg, err));
    // Second concurrent launch must be rejected cleanly
    std::string dup_err;
    WB_CHECK(!engine.start_benchmark(cfg, dup_err));
    engine.wait_for_idle();

    auto hist = engine.get_history();
    WB_CHECK(hist.size() >= 3);
    for (const auto& r : hist) {
        WB_CHECK(r.gflops > 0.0);
        WB_CHECK(r.median_ms > 0.0);
        WB_CHECK(r.validation.executed && r.validation.passed);
    }

    auto diag2 = collect_diagnostics_report();
    auto insights = generate_engineering_insights(diag2, hist);
    WB_CHECK(!insights.empty());

    auto md = export_report_markdown(diag2, hist, insights);
    auto csv = export_report_csv(hist);
    WB_CHECK(md.find("NVXK Engineering Intelligence Report") != std::string::npos);
    WB_CHECK(csv.find("gflops") != std::string::npos);

    // 7. Test Reliability 7-Shape Suite
    auto suite = engine.run_reliability_suite("f32", "auto_asm", 42, err);
    WB_CHECK(suite.size() == 7);
    for (const auto& v : suite) {
        WB_CHECK(v.executed && v.passed && v.nan_inf_count == 0);
    }

    // 8. Test REST API Handlers (Core + v5 Web-Only Telemetry, Pulse, SIMD, Config, Logs, CSV List)
    WorkbenchHttpServer srv(engine, "ui/web", "results");
    int code = 0;
    std::string ct;
    std::string state_json = srv.handle_api_request("GET", "/api/state", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(state_json.find("\"isa_matrix\"") != std::string::npos);
    WB_CHECK(state_json.find("\"insights\"") != std::string::npos);
    WB_CHECK(state_json.find("\"version\":\"5.0.0\"") != std::string::npos);
    WB_CHECK(state_json.find("\"unified_version\":\"5.0.0\"") != std::string::npos);

    // Index HTML served cleanly
    std::string html = srv.handle_api_request("GET", "/", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(html.find("NVXK") != std::string::npos);
    WB_CHECK(html.find("Knowledge Center") != std::string::npos);

    // Telemetry + Engine Pulse ring buffer
    std::string tel_json = srv.handle_api_request("GET", "/api/telemetry", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(tel_json.find("\"pulse\"") != std::string::npos);
    std::string pulse_json = srv.handle_api_request("GET", "/api/pulse/history", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(pulse_json.find("\"engine_state\"") != std::string::npos);

    // Google Highway 12-kernel SIMD benchmark
    std::string simd_json = srv.handle_api_request("POST", "/api/simd/benchmark", "{\"n\":4096,\"runs\":2}", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(simd_json.find("\"vec_add\"") != std::string::npos);
    WB_CHECK(simd_json.find("\"gelu_approx\"") != std::string::npos);
    WB_CHECK(simd_json.find("\"passed\":true") != std::string::npos);

    // Live RuntimeConfig GET/POST
    std::string cfg_post = srv.handle_api_request("POST", "/api/config",
        "{\"gemm_backend\":\"auto\",\"vector_backend\":\"auto\",\"memory_budget_mb\":32,\"enable_trace\":false}", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(cfg_post.find("\"memory_budget_mb\":32") != std::string::npos);

    // CSV results listing & path traversal guard
    std::string files_json = srv.handle_api_request("GET", "/api/results/files", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(files_json.find("\"files\"") != std::string::npos);
    std::string bad_import = srv.handle_api_request("POST", "/api/benchmark/import_csv",
                                                    "{\"file\":\"../secret.csv\"}", code, ct);
    WB_CHECK(code == 400);

    // 9. Generalized BLAS GEMM + /api/logs + /api/logs/clear
    const std::string blas_req =
        "{\"precision\":\"f32\",\"layout\":\"col\",\"trans_a\":\"N\",\"trans_b\":\"T\","
        "\"M\":16,\"N\":12,\"K\":10,\"alpha\":1.5,\"beta\":-0.5,\"threads\":1,\"validate\":true}";
    const std::string blas_res = srv.handle_api_request("POST", "/api/matrix_lab/blas", blas_req, code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(blas_res.find("\"success\":true") != std::string::npos);
    WB_CHECK(blas_res.find("\"passed\":true") != std::string::npos);

    const std::string logs_res = srv.handle_api_request("GET", "/api/logs", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(logs_res.find("Generalized BLAS GEMM") != std::string::npos);

    const std::string clr_res = srv.handle_api_request("POST", "/api/logs/clear", "", code, ct);
    WB_CHECK(code == 200);
    WB_CHECK(clr_res.find("\"ok\":true") != std::string::npos);

    
    nvxk_wb::WorkbenchEngine reg_engine;
    nvxk_wb::WorkbenchHttpServer reg_server(reg_engine, "ui/web", "results");
    // Regression 1 (CRIT-01): JSON parser must not confuse "trans_a":"N" with key "N"
    {
        int code = 0; std::string ct;
        std::string resp = reg_server.handle_api_request(
            "POST", "/api/matrix_lab/blas",
            R"({"precision":"f32","layout":"row","trans_a":"N","trans_b":"N","M":32,"K":32,"N":32,"alpha":1.5,"beta":-0.5,"validate":true})",
            code, ct);
        assert(code == 200);
        assert(resp.find("\"ok\":true") != std::string::npos);
        assert(resp.find("\"N\":32") != std::string::npos);
    }

    // Regression 2 (HIGH-01 + HIGH-05): POST /api/config affects /api/plan and reset restores defaults
    {
        int code = 0; std::string ct;
        std::string r1 = reg_server.handle_api_request(
            "POST", "/api/config",
            R"({"gemm_backend":"scalar","vector_backend":"auto","max_threads":1,"memory_budget_mb":64,"enable_hwloc_affinity":false,"enable_trace":false})",
            code, ct);
        assert(code == 200);
        std::string p1 = reg_server.handle_api_request(
            "POST", "/api/plan",
            R"({"M":256,"K":256,"N":256,"precision":"f32","backend":"auto_asm","threads":0,"budget_kb":65536})",
            code, ct);
        assert(code == 200);
        assert(p1.find("ScalarIkj") != std::string::npos);
        assert(p1.find("\"threads\":1") != std::string::npos);
        std::string rr = reg_server.handle_api_request("POST", "/api/config/reset", "{}", code, ct);
        assert(code == 200 && rr.find("\"ok\":true") != std::string::npos);
    }

    // Regression 3 (HIGH-07): i32_i64 real independent int64 verification
    {
        auto m = reg_engine.run_matrix_lab("gemm", "i32_i64", "auto", 16, 16, 16, 1, 64 * 1024 * 1024, 42, true);
        assert(m.success && m.validation.executed && m.validation.passed);
        assert(m.validation.reference_backend == "independent_exact_int64");
        assert(m.validation.max_abs_error == 0.0);
    }

    // Regression 4 (MED-07): import_csv_results must mark high error as FAIL and not fabricate sample_count=7
    {
        const std::string bad_csv = "nvxk_bad_import_test.csv";
        {
            std::ofstream out(bad_csv);
            out << "M,K,N,alg,req_t,used_t,min_s,med_s,mean_s,std_s,p95_s,p99_s,gflops,ws_kb,max_rel_err\n";
            out << "64,64,64,auto,1,1,0.001,0.001,0.001,0.0001,0.0011,0.0012,5.0,64.0,0.25\n";
        }
        const size_t n_imp = reg_engine.import_csv_results(bad_csv, "CSV:bad");
        std::remove(bad_csv.c_str());
        assert(n_imp == 1);
        (void)n_imp;
        auto hist = reg_engine.get_history();
        assert(!hist.empty());
        const auto& last = hist.back();
        assert(last.validation.executed && !last.validation.passed);
        assert(last.sample_count == 0);
        (void)hist;
        (void)last;
    }

    std::cout << "[PASS] All NVXK Web Performance Engineering Workbench C++17 integration tests succeeded.\n";
    return 0;
}
````

## File: CMakeLists.txt
````
cmake_minimum_required(VERSION 3.16)
project(NVXK VERSION 5.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# ============================================================================
# Unified Subsystem & Build Options (NVXK Core always enabled — Web-Only UI)
# ============================================================================
option(NVXK_ENABLE_HIGHWAY "Enable Google Highway portable runtime-dispatched SIMD subsystem" ON)
option(NVXK_ENABLE_BLIS "Enable BLIS high-performance matrix subsystem (requires libblis)" OFF)
option(NVXK_ENABLE_HWLOC "Enable hwloc hardware topology & affinity subsystem" ON)
option(NVXK_ENABLE_OPENMP "Enable OpenMP multi-threading" ON)
option(NVXK_ENABLE_TESTS "Build unit, numerical, and cross-backend tests" ON)
option(NVXK_ENABLE_BENCHMARKS "Build CLI & benchmark executables" ON)
option(NVXK_BUILD_SHARED "Build shared C ABI library (libnvxk)" ON)
option(NVXK_BUILD_WORKBENCH "Build NVXK Web Performance Engineering Workbench Server & Engine" ON)
option(NVXK_FORCE_SCALAR_FALLBACK "Force portable scalar fallback (disable AVX2 dispatch)" OFF)
option(NVXK_PORTABLE_BINARY "Avoid host-specific -march=native so binaries run on older CPUs" ON)
option(NVXK_USE_OPENBLAS "Enable optional OpenBLAS comparison baseline" OFF)
option(NVXK_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(NVXK_ENABLE_SANITIZERS "Enable AddressSanitizer + UndefinedBehaviorSanitizer" OFF)
option(NVXK_ENABLE_LTO "Enable Link-Time Optimization (IPO/LTO)" OFF)

find_package(Threads REQUIRED)
if(NVXK_ENABLE_OPENMP)
    find_package(OpenMP)
endif()

if(MSVC)
    set(NVXK_OPT_FLAGS /O2 /W4)
    set(NVXK_TEST_FLAGS /O2 /W4)
    if(NVXK_WARNINGS_AS_ERRORS)
        list(APPEND NVXK_OPT_FLAGS /WX)
    endif()
else()
    set(NVXK_OPT_FLAGS -O3 -Wall -Wextra)
    set(NVXK_TEST_FLAGS -O2 -Wall -Wextra)
    if(NOT NVXK_PORTABLE_BINARY)
        list(APPEND NVXK_OPT_FLAGS -march=native)
    endif()
    if(NVXK_WARNINGS_AS_ERRORS)
        list(APPEND NVXK_OPT_FLAGS -Werror)
    endif()
    if(NVXK_ENABLE_SANITIZERS)
        list(APPEND NVXK_OPT_FLAGS -O1 -g -fsanitize=address,undefined)
        list(APPEND NVXK_TEST_FLAGS -O1 -g -fsanitize=address,undefined)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

if(NVXK_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT NVXK_IPO_SUPPORTED)
    if(NVXK_IPO_SUPPORTED)
        set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
    endif()
endif()

# ============================================================================
# Optional Subsystems: Highway, BLIS, hwloc (Never mandatory for NVXK Core)
# ============================================================================
set(NVXK_SUBSYSTEM_LIBS "")
set(NVXK_SUBSYSTEM_DEFS "")
set(NVXK_SUBSYSTEM_INCS "")

if(NVXK_ENABLE_HIGHWAY)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/highway/hwy/targets.cc")
        add_library(nvxk_hwy STATIC
            third_party/highway/hwy/targets.cc
            third_party/highway/hwy/aligned_allocator.cc
            third_party/highway/hwy/per_target.cc
            third_party/highway/hwy/print.cc
            third_party/highway/hwy/abort.cc
        )
        target_include_directories(nvxk_hwy PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/highway")
        target_compile_definitions(nvxk_hwy PUBLIC HWY_STATIC_DEFINE)
        target_compile_options(nvxk_hwy PRIVATE ${NVXK_OPT_FLAGS})
        list(APPEND NVXK_SUBSYSTEM_LIBS nvxk_hwy)
        list(APPEND NVXK_SUBSYSTEM_DEFS NVXK_ENABLE_HIGHWAY=1 HWY_STATIC_DEFINE)
        list(APPEND NVXK_SUBSYSTEM_INCS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/highway")
    else()
        find_package(hwy QUIET)
        if(hwy_FOUND)
            list(APPEND NVXK_SUBSYSTEM_LIBS hwy::hwy)
            list(APPEND NVXK_SUBSYSTEM_DEFS NVXK_ENABLE_HIGHWAY=1)
        else()
            message(WARNING "NVXK_ENABLE_HIGHWAY=ON but Highway not found; building with scalar vector fallback.")
        endif()
    endif()
endif()

if(NVXK_ENABLE_BLIS)
    find_package(BLIS QUIET)
    if(BLIS_FOUND)
        list(APPEND NVXK_SUBSYSTEM_LIBS BLIS::BLIS)
        list(APPEND NVXK_SUBSYSTEM_DEFS NVXK_ENABLE_BLIS=1)
    else()
        message(WARNING "NVXK_ENABLE_BLIS=ON but libblis not found (set NVXK_BLIS_ROOT); falling back to NVXK native kernels.")
    endif()
endif()

if(NVXK_ENABLE_HWLOC)
    find_package(HWLOC QUIET)
    if(HWLOC_FOUND)
        list(APPEND NVXK_SUBSYSTEM_LIBS HWLOC::HWLOC)
        list(APPEND NVXK_SUBSYSTEM_DEFS NVXK_ENABLE_HWLOC=1)
    else()
        message(STATUS "System libhwloc not found; NVXK will use native CPUID/OS topology fallback.")
    endif()
endif()

# ============================================================================
# Layer 1-3: NVXK Core + Hardware Intelligence + Computational Backends
# ============================================================================
set(NVXK_CORE_SRCS
    src/nvxk_api.cpp
    src/nvxk_hw.cpp
    src/nvxk_kernels_avx2.cpp
    src/nvxk_kernels_scalar.cpp
    src/nvxk_planner.cpp
    src/nvxk_workspace.cpp
    src/core/nvxk_config.cpp
    src/core/nvxk_dispatcher.cpp
    src/topology/nvxk_topology.cpp
    src/backends/highway/nvxk_highway_backend.cpp
    src/backends/blis/nvxk_blis_backend.cpp
)

add_library(nvxk_core STATIC ${NVXK_CORE_SRCS})
target_include_directories(nvxk_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${NVXK_SUBSYSTEM_INCS}
)
target_compile_options(nvxk_core PRIVATE ${NVXK_OPT_FLAGS})
target_compile_definitions(nvxk_core PRIVATE ${NVXK_SUBSYSTEM_DEFS})
target_link_libraries(nvxk_core PUBLIC Threads::Threads PRIVATE ${NVXK_SUBSYSTEM_LIBS})

if(OpenMP_CXX_FOUND)
    target_link_libraries(nvxk_core PUBLIC OpenMP::OpenMP_CXX)
endif()
if(NVXK_FORCE_SCALAR_FALLBACK)
    target_compile_definitions(nvxk_core PUBLIC XK_FORCE_SCALAR_FALLBACK)
endif()
if(NVXK_USE_OPENBLAS)
    find_package(BLAS REQUIRED)
    target_compile_definitions(nvxk_core PUBLIC NVXK_USE_OPENBLAS)
    target_link_libraries(nvxk_core PUBLIC ${BLAS_LIBRARIES})
endif()

if(NVXK_BUILD_SHARED)
    add_library(nvxk_shared SHARED ${NVXK_CORE_SRCS})
    set_target_properties(nvxk_shared PROPERTIES OUTPUT_NAME nvxk CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
    target_include_directories(nvxk_shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${NVXK_SUBSYSTEM_INCS})
    target_compile_options(nvxk_shared PRIVATE ${NVXK_OPT_FLAGS})
    target_compile_definitions(nvxk_shared PRIVATE NVXK_BUILDING_DLL ${NVXK_SUBSYSTEM_DEFS})
    target_link_libraries(nvxk_shared PUBLIC Threads::Threads PRIVATE ${NVXK_SUBSYSTEM_LIBS})
    if(OpenMP_CXX_FOUND)
        target_link_libraries(nvxk_shared PUBLIC OpenMP::OpenMP_CXX)
    endif()
    if(NVXK_FORCE_SCALAR_FALLBACK)
        target_compile_definitions(nvxk_shared PUBLIC XK_FORCE_SCALAR_FALLBACK)
    endif()
    if(NVXK_USE_OPENBLAS)
        target_compile_definitions(nvxk_shared PUBLIC NVXK_USE_OPENBLAS)
        target_link_libraries(nvxk_shared PUBLIC ${BLAS_LIBRARIES})
    endif()
endif()

# ============================================================================
# Layer 4 & 5: CLI, Benchmarks, Tests & Web Performance Workbench
# ============================================================================
if(NVXK_ENABLE_BENCHMARKS)
    add_executable(nvxk benchmarks/main.cpp)
    target_compile_options(nvxk PRIVATE ${NVXK_OPT_FLAGS})
    target_link_libraries(nvxk PRIVATE nvxk_core)

    add_executable(nvxk_cli src/cli/nvxk_cli.cpp)
    target_compile_options(nvxk_cli PRIVATE ${NVXK_OPT_FLAGS})
    target_link_libraries(nvxk_cli PRIVATE nvxk_core)

    add_executable(my_app apps/my_app.cpp)
    target_compile_options(my_app PRIVATE ${NVXK_OPT_FLAGS})
    target_link_libraries(my_app PRIVATE nvxk_core)
endif()

if(NVXK_ENABLE_TESTS)
    enable_testing()
    add_executable(nvxk-test tests/nvxk_test.cpp)
    target_compile_options(nvxk-test PRIVATE ${NVXK_TEST_FLAGS})
    target_link_libraries(nvxk-test PRIVATE nvxk_core)
    add_test(NAME nvxk_core_tests COMMAND nvxk-test)

    add_executable(nvxk-unified-test tests/unified_integration_test.cpp)
    target_compile_options(nvxk-unified-test PRIVATE ${NVXK_TEST_FLAGS})
    target_link_libraries(nvxk-unified-test PRIVATE nvxk_core)
    add_test(NAME nvxk_unified_integration_tests COMMAND nvxk-unified-test)
endif()

if(NVXK_BUILD_WORKBENCH)
    set(NVXK_WORKBENCH_ENGINE_SRCS
        adapters/core_adapter/nvxk_adapter.cpp
        diagnostics/cpu/cpu_diagnostics.cpp
        benchmark/runner/workbench_engine.cpp
        benchmark/insights/insights_engine.cpp
        benchmark/reports/report_exporter.cpp
        ui/server/http_server.cpp
    )
    add_library(nvxk_workbench_engine STATIC ${NVXK_WORKBENCH_ENGINE_SRCS})
    target_compile_options(nvxk_workbench_engine PRIVATE ${NVXK_OPT_FLAGS})
    target_link_libraries(nvxk_workbench_engine PUBLIC nvxk_core Threads::Threads)
    if(WIN32)
        target_link_libraries(nvxk_workbench_engine PUBLIC ws2_32 psapi)
    endif()

    add_executable(nvxk_workbench ui/server/main.cpp)
    target_compile_options(nvxk_workbench PRIVATE ${NVXK_OPT_FLAGS})
    target_link_libraries(nvxk_workbench PRIVATE nvxk_workbench_engine)

  if(NVXK_ENABLE_TESTS)
        add_executable(workbench-test tests/workbench_test.cpp)
        target_compile_options(workbench-test PRIVATE ${NVXK_TEST_FLAGS})
        target_link_libraries(workbench-test PRIVATE nvxk_workbench_engine)
        add_test(NAME nvxk_workbench_tests COMMAND workbench-test WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
endif()
````

## File: makefile
````makefile
# NVXK Unified Computing Engine v5 — Portable Makefile
CXX ?= g++
CC  ?= gcc
NO_OMP ?= 0
ifeq ($(NO_OMP),1)
OMP_FLAG =
else
OMP_FLAG = -fopenmp
endif

ENABLE_HIGHWAY ?= 1
ENABLE_HWLOC   ?= 0
ENABLE_BLIS    ?= 0

CXXFLAGS = -std=c++17 -O3 $(OMP_FLAG) -Wall -Wextra -Iinclude -Isrc
TESTFLAGS = -std=c++17 -O2 $(OMP_FLAG) -Wall -Wextra -Iinclude -Isrc
SANFLAGS = -std=c++17 -O1 -g -fsanitize=address,undefined $(OMP_FLAG) -Wall -Wextra -Iinclude -Isrc

SUBSYS_CPPFLAGS =
SUBSYS_LDLIBS   =

ifeq ($(ENABLE_HIGHWAY),1)
HWY_INC ?= third_party/highway
SUBSYS_CPPFLAGS += -DNVXK_ENABLE_HIGHWAY=1 -DHWY_STATIC_DEFINE -I$(HWY_INC)
ifneq ($(HWY_LIB),)
SUBSYS_LDLIBS += $(HWY_LIB)
else
HWY_SRCS = third_party/highway/hwy/targets.cc \
           third_party/highway/hwy/aligned_allocator.cc \
           third_party/highway/hwy/per_target.cc \
           third_party/highway/hwy/print.cc \
           third_party/highway/hwy/abort.cc
endif
endif

ifeq ($(ENABLE_HWLOC),1)
HWLOC_INC ?= third_party/hwloc/include
SUBSYS_CPPFLAGS += -DNVXK_ENABLE_HWLOC=1 -I$(HWLOC_INC)
ifneq ($(HWLOC_GEN_INC),)
SUBSYS_CPPFLAGS += -I$(HWLOC_GEN_INC)
endif
ifneq ($(HWLOC_LIB),)
SUBSYS_LDLIBS += $(HWLOC_LIB)
else
SUBSYS_LDLIBS += -lhwloc
endif
endif

ifeq ($(ENABLE_BLIS),1)
SUBSYS_CPPFLAGS += -DNVXK_ENABLE_BLIS=1 $(BLIS_CFLAGS)
SUBSYS_LDLIBS += $(if $(BLIS_LIBS),$(BLIS_LIBS),-lblis)
endif

CORE_SRCS = src/nvxk_api.cpp src/nvxk_hw.cpp src/nvxk_kernels_avx2.cpp \
            src/nvxk_kernels_scalar.cpp src/nvxk_planner.cpp src/nvxk_workspace.cpp \
            src/core/nvxk_config.cpp src/core/nvxk_dispatcher.cpp \
            src/topology/nvxk_topology.cpp \
            src/backends/highway/nvxk_highway_backend.cpp \
            src/backends/blis/nvxk_blis_backend.cpp $(HWY_SRCS)

WB_SRCS = adapters/core_adapter/nvxk_adapter.cpp \
          diagnostics/cpu/cpu_diagnostics.cpp \
          benchmark/runner/workbench_engine.cpp \
          benchmark/insights/insights_engine.cpp \
          benchmark/reports/report_exporter.cpp \
          ui/server/http_server.cpp

UNAME_S := $(shell uname -s 2>/dev/null || echo Windows)
ifeq ($(UNAME_S),Linux)
SHARED_LIB = libnvxk.so
SHARED_FLAGS = -fPIC -shared -fvisibility=hidden -DNVXK_BUILDING_DLL
SYS_LDLIBS = -pthread -lm
else ifeq ($(UNAME_S),Darwin)
SHARED_LIB = libnvxk.dylib
SHARED_FLAGS = -fPIC -dynamiclib -fvisibility=hidden -DNVXK_BUILDING_DLL
SYS_LDLIBS = -pthread -lm
else
SHARED_LIB = nvxk.dll
SHARED_FLAGS = -shared -DNVXK_BUILDING_DLL
SYS_LDLIBS = -lws2_32 -lpsapi
endif

OBJ_DIR = .build_obj
CORE_OBJS = $(patsubst %.cc,$(OBJ_DIR)/%.o,$(patsubst %.cpp,$(OBJ_DIR)/%.o,$(CORE_SRCS)))
WB_OBJS   = $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(WB_SRCS))

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -c $< -o $@

all: nvxk_cli nvxk my_app $(SHARED_LIB) nvxk_workbench

nvxk_cli: src/cli/nvxk_cli.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -o $@ src/cli/nvxk_cli.cpp $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

nvxk: benchmarks/main.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -o $@ benchmarks/main.cpp $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

my_app: apps/my_app.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -o $@ apps/my_app.cpp $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

$(SHARED_LIB): $(CORE_SRCS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) $(SHARED_FLAGS) -o $@ $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

nvxk_workbench: ui/server/main.cpp $(WB_OBJS) $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(SUBSYS_CPPFLAGS) -o $@ ui/server/main.cpp $(WB_OBJS) $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

nvxk-test: tests/nvxk_test.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(TESTFLAGS) $(SUBSYS_CPPFLAGS) -o $@ tests/nvxk_test.cpp $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

nvxk-unified-test: tests/unified_integration_test.cpp $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(TESTFLAGS) $(SUBSYS_CPPFLAGS) -o $@ tests/unified_integration_test.cpp $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

workbench-test: tests/workbench_test.cpp $(WB_OBJS) $(CORE_OBJS)
	$(CXX) $(CPPFLAGS) $(TESTFLAGS) $(SUBSYS_CPPFLAGS) -o $@ tests/workbench_test.cpp $(WB_OBJS) $(CORE_OBJS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)

debug: CXXFLAGS := -std=c++17 -O0 -g $(OMP_FLAG) -Wall -Wextra -Iinclude -Isrc
debug: clean all

scalar: CXXFLAGS += -DXK_FORCE_SCALAR_FALLBACK
scalar: clean all

test: nvxk-test nvxk-unified-test workbench-test
	./nvxk-test
	./nvxk-unified-test
	./workbench-test

test-scalar: tests/nvxk_test.cpp tests/unified_integration_test.cpp $(CORE_SRCS)
	$(CXX) $(CPPFLAGS) $(TESTFLAGS) -DXK_FORCE_SCALAR_FALLBACK $(SUBSYS_CPPFLAGS) -o nvxk-test-scalar tests/nvxk_test.cpp $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)
	./nvxk-test-scalar
	$(CXX) $(CPPFLAGS) $(TESTFLAGS) -DXK_FORCE_SCALAR_FALLBACK $(SUBSYS_CPPFLAGS) -o nvxk-unified-test-scalar tests/unified_integration_test.cpp $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)
	./nvxk-unified-test-scalar

test-san: tests/nvxk_test.cpp tests/unified_integration_test.cpp $(CORE_SRCS)
	$(CXX) $(CPPFLAGS) $(SANFLAGS) $(SUBSYS_CPPFLAGS) -o nvxk-test-san tests/nvxk_test.cpp $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)
	./nvxk-test-san
	$(CXX) $(CPPFLAGS) $(SANFLAGS) $(SUBSYS_CPPFLAGS) -o nvxk-unified-test-san tests/unified_integration_test.cpp $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)
	./nvxk-unified-test-san
	$(CXX) $(CPPFLAGS) $(SANFLAGS) $(SUBSYS_CPPFLAGS) -o workbench-test-san tests/workbench_test.cpp $(WB_SRCS) $(CORE_SRCS) $(SUBSYS_LDLIBS) $(SYS_LDLIBS) $(LDLIBS)
	./workbench-test-san

.PHONY: all debug scalar test test-scalar test-san clean
clean:
	rm -rf $(OBJ_DIR) nvxk_cli nvxk my_app nvxk_workbench nvxk-test nvxk-test-scalar nvxk-unified-test nvxk-unified-test-scalar nvxk-unified-test-san workbench-test workbench-test-san libnvxk.so libnvxk.dylib nvxk.dll
````

## File: src/nvxk_api.cpp
````cpp
#include "nvxk_internal.h"
#include <nvxk_c.h>
#include <nvxk/blas_backend.hpp>
#include <nvxk/simd.hpp>
#include <algorithm>
#include <cstring>
#include <vector>
#include <new>
#include <stdexcept>
#include <string>

#ifdef NVXK_USE_OPENBLAS
#include <cblas.h>
#include <climits>
#endif

namespace xk_internal {

XK_Workspace& default_thread_workspace() {
    static thread_local XK_Workspace tl_ws(64 * 1024 * 1024);
    return tl_ws;
}

}  // namespace xk_internal

namespace {

thread_local std::string g_last_c_error;

void set_c_error(const char* msg) {
    g_last_c_error = msg ? msg : "";
}

size_t resolve_effective_budget(size_t workload_budget, const XK_Workspace& ws) {
    const size_t ws_budget = ws.memory_budget_bytes();
    if (workload_budget == 0) return ws_budget;
    if (ws_budget == 0) return workload_budget;
    return std::min(workload_budget, ws_budget);
}

}  // namespace

// ============================================================================
// Vector Add APIs
// ============================================================================
void vector_add_avx2(const float* a, const float* b, float* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f32_dispatch(a, b, c, n);
}

void vector_add_avx2(const double* a, const double* b, double* c, size_t n) {
    if (n == 0) return;
    if (a == nullptr || b == nullptr || c == nullptr) {
        throw std::invalid_argument("vector_add_avx2: null vector pointer");
    }
    xk_internal::vector_add_avx2_f64_dispatch(a, b, c, n);
}

// ============================================================================
// Adaptive Execution Entrypoints (f32 & f64)
// ============================================================================
XK_ExecutionPlan XK_gemm_ex(const float* A, const float* B, float* C,
                            const XK_WorkloadDesc& workload,
                            XK_Workspace* workspace,
                            const XK_HardwareProfile* profile,
                            int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(float);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_m_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
        xk_internal::gemm_avx2_thin_n_f32(A, B, C, M, K, N, plan.threads,
                                          actual_thread_count);
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f32_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f32(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f32(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}

XK_ExecutionPlan XK_gemm_f64_ex(const double* A, const double* B, double* C,
                                const XK_WorkloadDesc& workload,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count) {
    const size_t M = workload.M;
    const size_t K = workload.K;
    const size_t N = workload.N;
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_desc = workload;
    eff_desc.elem_bytes = sizeof(double);
    eff_desc.memory_budget_bytes =
        resolve_effective_budget(workload.memory_budget_bytes, ws);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_ExecutionPlan plan = XK_plan_gemm(eff_desc, active);

    if (M == 0 || N == 0) return plan;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_f64_ex");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_f64_ex");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return plan;
    }

    if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
         plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) &&
        XK_has_avx2_fma()) {
        const bool use_asm = eff_desc.prefer_asm_kernel && XK_has_avx2_asm_kernel();
        if (plan.threads > 1) {
            xk_internal::gemm_avx2_blis_f64_omp(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc,
                plan.threads, plan.axis, ws, actual_thread_count, use_asm);
        } else {
            xk_internal::gemm_avx2_blis_f64(
                A, B, C, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
        }
        return plan;
    }

    xk_internal::scalar_gemm_f64(A, B, C, M, K, N, plan.threads, actual_thread_count);
    return plan;
}


// ============================================================================
// Generalized BLAS-Style GEMM (v3.0+): C = alpha * op(A) * op(B) + beta * C
// ============================================================================
namespace {

size_t checked_strided_span_bytes(size_t outer_dim, size_t inner_dim,
                                  size_t ld, size_t elem_bytes,
                                  const char* label) {
    if (outer_dim == 0 || inner_dim == 0) return 0;
    if (ld < inner_dim) {
        throw std::invalid_argument(std::string(label) + ": leading dimension is smaller than inner dimension");
    }
    const size_t full_rows = xk_detail::checked_element_count(outer_dim - 1, ld);
    if (full_rows > std::numeric_limits<size_t>::max() - inner_dim) {
        throw std::length_error(std::string(label) + ": matrix strided span overflows size_t");
    }
    const size_t span_elems = full_rows + inner_dim;
    return xk_detail::checked_element_count(span_elems, elem_bytes);
}

template <typename T>
XK_ExecutionPlan gemm_blas_impl(XK_Layout layout,
                                XK_Transpose trans_a,
                                XK_Transpose trans_b,
                                size_t M, size_t N, size_t K,
                                T alpha, const T* A, size_t lda,
                                const T* B, size_t ldb,
                                T beta, T* C, size_t ldc,
                                const XK_WorkloadDesc* opts,
                                XK_Workspace* workspace,
                                const XK_HardwareProfile* profile,
                                int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;

    // Canonicalize ColMajor into equivalent RowMajor via:
    //   C^T = alpha * op(B)^T * op(A)^T + beta * C^T
    if (layout == XK_Layout::ColMajor) {
        return gemm_blas_impl<T>(XK_Layout::RowMajor,
                                 trans_b, trans_a,
                                 N, M, K,
                                 alpha, B, ldb,
                                 A, lda,
                                 beta, C, ldc,
                                 opts, workspace, profile, actual_thread_count);
    }

    // Now layout is strictly RowMajor.
    const bool ta = (trans_a == XK_Transpose::Trans);
    const bool tb = (trans_b == XK_Transpose::Trans);
    const size_t a_rows = ta ? K : M;
    const size_t a_cols = ta ? M : K;
    const size_t b_rows = tb ? N : K;
    const size_t b_cols = tb ? K : N;

    // Validate leading dimensions even when M==0 or N==0 if positive inner dim
    if (a_rows > 0 && a_cols > 0 && lda < a_cols) {
        throw std::invalid_argument("XK_gemm_blas: lda is smaller than required minimum");
    }
    if (b_rows > 0 && b_cols > 0 && ldb < b_cols) {
        throw std::invalid_argument("XK_gemm_blas: ldb is smaller than required minimum");
    }
    if (M > 0 && N > 0 && ldc < N) {
        throw std::invalid_argument("XK_gemm_blas: ldc is smaller than N");
    }

    XK_WorkloadDesc wd = opts ? *opts : XK_WorkloadDesc(M, K, N, sizeof(T));
    wd.M = M;
    wd.K = K;
    wd.N = N;
    wd.elem_bytes = sizeof(T);

    const XK_HardwareProfile active =
        profile ? *profile : XK_get_active_profile();
    XK_Workspace& ws = workspace ? *workspace : xk_internal::default_thread_workspace();
    XK_WorkloadDesc eff_wd = wd;
    eff_wd.memory_budget_bytes = resolve_effective_budget(wd.memory_budget_bytes, ws);
    XK_ExecutionPlan plan = XK_plan_gemm(eff_wd, active);

    if (M == 0 || N == 0) return plan;

    if (C == nullptr) {
        throw std::invalid_argument("XK_gemm_blas: null output matrix C");
    }

    const size_t c_bytes = checked_strided_span_bytes(M, N, ldc, sizeof(T), "XK_gemm_blas(C)");

    // Handle K == 0 or alpha == 0 cleanly (NaN-safe when beta == 0)
    const T zero = static_cast<T>(0);
    const T one = static_cast<T>(1);
    if (K == 0 || alpha == zero) {
        if (beta == zero) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] = zero;
            }
        } else if (beta != one) {
            for (size_t i = 0; i < M; ++i) {
                T* c_row = C + i * ldc;
                for (size_t j = 0; j < N; ++j) c_row[j] *= beta;
            }
        }
        return plan;
    }

    if (A == nullptr || B == nullptr) {
        throw std::invalid_argument("XK_gemm_blas: null input matrix A or B");
    }

    const size_t a_bytes = checked_strided_span_bytes(a_rows, a_cols, lda, sizeof(T), "XK_gemm_blas(A)");
    const size_t b_bytes = checked_strided_span_bytes(b_rows, b_cols, ldb, sizeof(T), "XK_gemm_blas(B)");
    if (xk_detail::ranges_overlap(C, c_bytes, A, a_bytes) ||
        xk_detail::ranges_overlap(C, c_bytes, B, b_bytes)) {
        throw std::invalid_argument("XK_gemm_blas: output matrix C must not alias A or B");
    }

    // Zero-overhead fast-path: RowMajor, NoTrans, NoTrans, alpha=1, beta=0, tight ld
    // Reuse already-computed `plan` instead of re-invoking XK_plan_gemm (ARC-01).
    if (!ta && !tb && alpha == one && beta == zero &&
        lda == K && ldb == N && ldc == N) {
        if (sizeof(T) == sizeof(float)) {
            const float* af = reinterpret_cast<const float*>(A);
            const float* bf = reinterpret_cast<const float*>(B);
            float* cf = reinterpret_cast<float*>(C);
            if (plan.kernel == XK_KernelKind::Avx2ThinM && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_m_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if (plan.kernel == XK_KernelKind::Avx2ThinN && XK_has_avx2_fma()) {
                xk_internal::gemm_avx2_thin_n_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            } else if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                        plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm);
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f32_omp(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f32(
                        af, bf, cf, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f32(af, bf, cf, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        } else {
            const double* ad = reinterpret_cast<const double*>(A);
            const double* bd = reinterpret_cast<const double*>(B);
            double* cd = reinterpret_cast<double*>(C);
            if ((plan.kernel == XK_KernelKind::Avx2Blis6x16 ||
                 plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) && XK_has_avx2_fma()) {
                const bool use_asm = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
                if (plan.threads > 1) {
                    xk_internal::gemm_avx2_blis_f64_omp(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc,
                        plan.threads, plan.axis, ws, actual_thread_count, use_asm);
                } else {
                    xk_internal::gemm_avx2_blis_f64(
                        ad, bd, cd, M, K, N, plan.mc, plan.kc, plan.nc, ws, use_asm);
                }
            } else {
                xk_internal::scalar_gemm_f64(ad, bd, cd, M, K, N, plan.threads, actual_thread_count);
            }
            return plan;
        }
    }

    // Enforce workspace budget when general BLAS path uses packed BLIS kernels on Thin-M/Thin-N shapes
    if (XK_has_avx2_fma() &&
        (plan.kernel == XK_KernelKind::Avx2ThinM || plan.kernel == XK_KernelKind::Avx2ThinN)) {
        const size_t mr = 6;
        const size_t nr = (sizeof(T) == sizeof(double)) ? 8 : 16;
        const size_t align_elems = (sizeof(T) >= 64) ? 1 : (64 / sizeof(T));
        auto calc_ws = [&](size_t mc_v, size_t kc_v, size_t nc_v, int th) -> size_t {
            const size_t mc_c = xk_detail::checked_round_up(std::min(M, mc_v), mr);
            const size_t kc_c = std::min(K, kc_v);
            const size_t nc_c = xk_detail::checked_round_up(std::min(N, nc_v), nr);
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(kc_c, nc_c), sizeof(T));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_c, kc_c), align_elems);
            const size_t a_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(a_slot, static_cast<size_t>(std::max(1, th))), sizeof(T));
            return (b_b > std::numeric_limits<size_t>::max() - a_b)
                       ? std::numeric_limits<size_t>::max()
                       : (b_b + a_b);
        };
        plan.kernel = (eff_wd.prefer_asm_kernel && sizeof(T) == sizeof(float) && XK_has_avx2_asm_kernel())
                          ? XK_KernelKind::Avx2Blis6x16Asm
                          : XK_KernelKind::Avx2Blis6x16;
        if (eff_wd.memory_budget_bytes > 0) {
            bool fits = true;
            while (calc_ws(plan.mc, plan.kc, plan.nc, plan.threads) > eff_wd.memory_budget_bytes) {
                plan.explanation.budget_clamped = true;
                if (plan.nc > nr) {
                    plan.nc = std::max(nr, ((plan.nc / 2) / nr) * nr);
                } else if (plan.mc > mr) {
                    plan.mc = std::max(mr, ((plan.mc / 2) / mr) * mr);
                } else if (plan.kc > 16) {
                    plan.kc = std::max(static_cast<size_t>(16), ((plan.kc / 2) / 16) * 16);
                } else if (plan.kc > 1) {
                    plan.kc = std::max(static_cast<size_t>(1), plan.kc / 2);
                } else if (plan.threads > 1) {
                    plan.threads = std::max(1, plan.threads / 2);
                } else {
                    fits = false;
                    break;
                }
            }
            if (!fits) {
                plan.kernel = XK_KernelKind::ScalarIkj;
                plan.required_workspace_bytes = 0;
            } else {
                plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
            }
        } else {
            plan.required_workspace_bytes = calc_ws(plan.mc, plan.kc, plan.nc, plan.threads);
        }
    }

    // Zero-staging stride-aware AVX2+FMA BLIS path for general Trans/strided/alpha/beta:
    // Eliminates full-matrix staging copies (0 extra heap allocation beyond XK_Workspace).
    if (XK_has_avx2_fma() && plan.kernel != XK_KernelKind::ScalarIkj) {
        const bool use_asm = (plan.kernel == XK_KernelKind::Avx2Blis6x16Asm) ||
                             (eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel());
        if (sizeof(T) == sizeof(float)) {
            xk_internal::gemm_avx2_blis_blas_f32(
                trans_a, trans_b, M, N, K,
                static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
                reinterpret_cast<const float*>(B), ldb,
                static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm);
        } else {
            const bool use_asm_f64 = eff_wd.prefer_asm_kernel && XK_has_avx2_asm_kernel();
            xk_internal::gemm_avx2_blis_blas_f64(
                trans_a, trans_b, M, N, K,
                static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
                reinterpret_cast<const double*>(B), ldb,
                static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
                plan.mc, plan.kc, plan.nc, plan.threads, plan.axis, ws,
                actual_thread_count, use_asm_f64);
        }
        return plan;
    }

    // Zero-allocation portable scalar BLAS fallback
    plan.kernel = XK_KernelKind::ScalarIkj;
    plan.required_workspace_bytes = 0;
    if (sizeof(T) == sizeof(float)) {
        xk_internal::scalar_gemm_blas_f32(
            trans_a, trans_b, M, N, K,
            static_cast<float>(alpha), reinterpret_cast<const float*>(A), lda,
            reinterpret_cast<const float*>(B), ldb,
            static_cast<float>(beta), reinterpret_cast<float*>(C), ldc,
            plan.threads, actual_thread_count);
    } else {
        xk_internal::scalar_gemm_blas_f64(
            trans_a, trans_b, M, N, K,
            static_cast<double>(alpha), reinterpret_cast<const double*>(A), lda,
            reinterpret_cast<const double*>(B), ldb,
            static_cast<double>(beta), reinterpret_cast<double*>(C), ldc,
            plan.threads, actual_thread_count);
    }
    return plan;
}

}  // namespace

const char* XK_version_string() {
    return "5.0.0";
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              float alpha, const float* A, size_t lda,
                              const float* B, size_t ldb,
                              float beta, float* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<float>(layout, trans_a, trans_b, M, N, K,
                                 alpha, A, lda, B, ldb, beta, C, ldc,
                                 opts, workspace, profile, actual_thread_count);
}

XK_ExecutionPlan XK_gemm_blas(XK_Layout layout,
                              XK_Transpose trans_a,
                              XK_Transpose trans_b,
                              size_t M, size_t N, size_t K,
                              double alpha, const double* A, size_t lda,
                              const double* B, size_t ldb,
                              double beta, double* C, size_t ldc,
                              const XK_WorkloadDesc* opts,
                              XK_Workspace* workspace,
                              const XK_HardwareProfile* profile,
                              int* actual_thread_count) {
    return gemm_blas_impl<double>(layout, trans_a, trans_b, M, N, K,
                                  alpha, A, lda, B, ldb, beta, C, ldc,
                                  opts, workspace, profile, actual_thread_count);
}

// ============================================================================
// Public Square APIs (100% Backward-Compatible)
// ============================================================================
void XK_naive(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_naive(A, B, C, N, N, N);
}

void XK_ikj(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_ikj(A, B, C, N, N, N);
}

void XK_avx2(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_avx2(A, B, C, N, N, N);
}

void XK_auto(const float* A, const float* B, float* C, size_t N) {
    XK_gemm(A, B, C, N, N, N);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N) {
    XK_gemm_blocked(A, B, C, N, N, N, 64);
}

void XK_blocked(const float* A, const float* B, float* C, size_t N, size_t block_size) {
    XK_gemm_blocked(A, B, C, N, N, N, block_size);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N,
                 int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

void XK_avx2_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, 0);
}

void XK_omp(const float* A, const float* B, float* C, size_t N,
            int thread_count, int* actual_thread_count) {
    XK_gemm_omp(A, B, C, N, N, N, thread_count, actual_thread_count);
}

// ============================================================================
// Public Rectangular GEMM APIs
// ============================================================================
void XK_gemm_avx2(const float* A, const float* B, float* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm_avx2_asm(const float* A, const float* B, float* C,
                      size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2_asm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_avx2_asm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = true;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, true);
}

void XK_gemm_avx2(const double* A, const double* B, double* C,
                  size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_avx2");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(double), sizeof(double), sizeof(double),
                                    "XK_gemm_avx2");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0;
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(double));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = 1; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f64(A, B, C, M, K, N, p.mc, p.kc, p.nc, ws, false);
}

void XK_gemm(const float* A, const float* B, float* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(float));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_ex(A, B, C, desc);
}

void XK_gemm(const double* A, const double* B, double* C,
             size_t M, size_t K, size_t N) {
    XK_WorkloadDesc desc(M, K, N, sizeof(double));
    desc.mode = XK_ExecMode::Auto;
    XK_gemm_f64_ex(A, B, C, desc);
}

void XK_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                     size_t M, size_t K, size_t N) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_i32_i64");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(int32_t), sizeof(int32_t), sizeof(int64_t),
                                    "XK_gemm_i32_i64");
    xk_internal::scalar_gemm_i32_i64(A, B, C, M, K, N);
}

void XK_gemm_blocked(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, size_t block_size) {
    if (block_size == 0) throw std::invalid_argument("block size must be positive");
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_blocked");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_blocked");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    size_t mc = std::max(static_cast<size_t>(6), (block_size / 6) * 6);
    size_t kc = std::max(static_cast<size_t>(1), block_size);
    size_t nc = std::max(static_cast<size_t>(16),
                         xk_detail::checked_round_up(block_size, 16));
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    const size_t budget = ws.memory_budget_bytes();
    if (budget > 0) {
        auto need_bytes = [&](size_t c_mc, size_t c_kc, size_t c_nc) -> size_t {
            const size_t mc_cap = xk_detail::checked_round_up(std::min(M, c_mc), 6);
            const size_t kc_cap = std::min(K, c_kc);
            const size_t nc_cap = xk_detail::checked_round_up(std::min(N, c_nc), 16);
            const size_t b_b = xk_detail::checked_element_count(
                xk_detail::checked_element_count(kc_cap, nc_cap), sizeof(float));
            const size_t a_slot = xk_detail::checked_round_up(
                xk_detail::checked_element_count(mc_cap, kc_cap), 16);
            const size_t a_b = xk_detail::checked_element_count(a_slot, sizeof(float));
            if (b_b > std::numeric_limits<size_t>::max() - a_b) {
                return std::numeric_limits<size_t>::max();
            }
            return b_b + a_b;
        };
        while (need_bytes(mc, kc, nc) > budget) {
            if (nc > 16) nc = std::max(static_cast<size_t>(16), ((nc / 2) / 16) * 16);
            else if (mc > 6) mc = std::max(static_cast<size_t>(6), ((mc / 2) / 6) * 6);
            else if (kc > 1) kc = std::max(static_cast<size_t>(1), kc / 2);
            else {
                xk_internal::scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
                return;
            }
        }
    }
    xk_internal::gemm_avx2_blis_f32(A, B, C, M, K, N, mc, kc, nc, ws, false);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count,
                 int* actual_thread_count) {
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    xk_detail::checked_element_count(M, N);
    if (actual_thread_count != 0) *actual_thread_count = 1;
    if (thread_count < 1) thread_count = 1;
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_gemm_omp");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_gemm_omp");
    if (K == 0 || thread_count == 1) {
        XK_gemm_avx2(A, B, C, M, K, N);
        return;
    }
    XK_Workspace& ws = xk_internal::default_thread_workspace();
    XK_WorkloadDesc wd(M, K, N, sizeof(float));
    wd.mode = XK_ExecMode::Manual; wd.manual_threads = thread_count; wd.prefer_asm_kernel = false;
    wd.memory_budget_bytes = resolve_effective_budget(0, ws);
    const XK_ExecutionPlan p = XK_plan_gemm(wd, XK_get_active_profile());
    xk_internal::gemm_avx2_blis_f32_omp(
        A, B, C, M, K, N, p.mc, p.kc, p.nc, thread_count,
        XK_ParallelAxis::Auto, ws, actual_thread_count, false);
}

void XK_gemm_omp(const float* A, const float* B, float* C,
                 size_t M, size_t K, size_t N, int thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, 0);
}

void XK_gemm_packed_omp(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N, int thread_count,
                        int* actual_thread_count) {
    XK_gemm_omp(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#ifdef NVXK_USE_OPENBLAS
void XK_cblas_sgemm(const float* A, const float* B, float* C,
                    size_t M, size_t K, size_t N) {
    if (M > static_cast<size_t>(INT_MAX) ||
        K > static_cast<size_t>(INT_MAX) ||
        N > static_cast<size_t>(INT_MAX)) {
        throw std::length_error("OpenBLAS dimensions exceed the CBLAS integer range");
    }
    xk_detail::checked_element_count(M, K);
    xk_detail::checked_element_count(K, N);
    const size_t c_count = xk_detail::checked_element_count(M, N);
    if (M == 0 || N == 0) return;
    xk_detail::validate_ptrs(A, B, C, M, K, N, "XK_cblas_sgemm");
    xk_detail::validate_no_aliasing(A, B, C, M, K, N,
                                    sizeof(float), sizeof(float), sizeof(float),
                                    "XK_cblas_sgemm");
    if (K == 0) {
        for (size_t i = 0; i < c_count; ++i) C[i] = 0.0f;
        return;
    }
    cblas_sgemm(CblasRowMajor, CblasNoTrans, CblasNoTrans,
                static_cast<int>(M), static_cast<int>(N), static_cast<int>(K),
                1.0f, A, static_cast<int>(K), B, static_cast<int>(N),
                0.0f, C, static_cast<int>(N));
}
#endif

// ============================================================================
// Stable C ABI Implementation (Zero-Overhead FFI)
// ============================================================================
extern "C" {

NVXK_API int nvxk_version_major(void) { return NVXK_VERSION_MAJOR; }
NVXK_API int nvxk_version_minor(void) { return NVXK_VERSION_MINOR; }
NVXK_API int nvxk_version_patch(void) { return NVXK_VERSION_PATCH; }
NVXK_API const char* nvxk_version_string(void) { return XK_version_string(); }

NVXK_API int nvxk_get_hw_info(nvxk_hw_info_t* out_info) {
    if (out_info == nullptr) {
        set_c_error("nvxk_get_hw_info: out_info is null");
        return NVXK_ERR_INVALID_ARG;
    }
    try {
        XK_HardwareInfo hw = XK_detect_hardware();
        std::memset(out_info, 0, sizeof(nvxk_hw_info_t));
        out_info->physical_cores = hw.physical_cores;
        out_info->logical_threads = hw.logical_threads;
        out_info->l1d_bytes = hw.l1d_bytes;
        out_info->l2_bytes = hw.l2_bytes;
        out_info->l3_bytes = hw.l3_bytes;
        out_info->has_avx2 = hw.has_avx2 ? 1 : 0;
        out_info->has_fma = hw.has_fma ? 1 : 0;
        out_info->has_avx512f = hw.has_avx512f ? 1 : 0;
        out_info->has_neon = hw.has_neon ? 1 : 0;
        out_info->has_asm_kernel = XK_has_avx2_asm_kernel() ? 1 : 0;
        std::strncpy(out_info->vendor, hw.vendor.c_str(), sizeof(out_info->vendor) - 1);
        std::strncpy(out_info->brand, hw.brand.c_str(), sizeof(out_info->brand) - 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           float alpha, const float* A, size_t lda,
                           const float* B, size_t ldb,
                           float beta, float* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_sgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm_ex(int layout, int trans_a, int trans_b,
                           size_t M, size_t N, size_t K,
                           double alpha, const double* A, size_t lda,
                           const double* B, size_t ldb,
                           double beta, double* C, size_t ldc,
                           int threads, int* out_threads_used) {
    try {
        if (layout != NVXK_ROW_MAJOR && layout != NVXK_COL_MAJOR) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid layout enum");
        }
        if (trans_a != NVXK_NO_TRANS && trans_a != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_a enum");
        }
        if (trans_b != NVXK_NO_TRANS && trans_b != NVXK_TRANS) {
            throw std::invalid_argument("nvxk_dgemm_ex: invalid trans_b enum");
        }
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        if (threads > 0) {
            wd.mode = XK_ExecMode::Manual;
            wd.manual_threads = threads;
        } else {
            wd.mode = XK_ExecMode::Auto;
        }
        XK_gemm_blas(layout == NVXK_COL_MAJOR ? XK_Layout::ColMajor : XK_Layout::RowMajor,
                     trans_a == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     trans_b == NVXK_TRANS ? XK_Transpose::Trans : XK_Transpose::NoTrans,
                     M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                     &wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_has_avx2_fma(void) {
    return XK_has_avx2_fma() ? 1 : 0;
}

NVXK_API int nvxk_calibrate(double budget_ms) {
    try {
        XK_HardwareProfile p = XK_calibrate_hardware(budget_ms);
        XK_set_active_profile(p);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemm_manual(const float* A, const float* B, float* C,
                               size_t M, size_t K, size_t N,
                               int threads, int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(float));
        wd.mode = XK_ExecMode::Manual;
        wd.manual_threads = threads;
        XK_gemm_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dgemm(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        int* out_threads_used) {
    try {
        XK_WorkloadDesc wd(M, K, N, sizeof(double));
        wd.mode = XK_ExecMode::Auto;
        XK_gemm_f64_ex(A, B, C, wd, nullptr, nullptr, out_threads_used);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what());
        return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                               size_t M, size_t K, size_t N) {
    try {
        XK_gemm_i32_i64(A, B, C, M, K, N);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what());
        return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_LENGTH;
    } catch (const std::overflow_error& e) {
        set_c_error(e.what());
        return NVXK_ERR_OVERFLOW;
    } catch (const std::exception& e) {
        set_c_error(e.what());
        return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error");
        return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssyrk(int uplo, int trans, size_t N, size_t K,
                        float alpha, const float* A, size_t lda,
                        float beta, float* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_ssyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f32(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dsyrk(int uplo, int trans, size_t N, size_t K,
                        double alpha, const double* A, size_t lda,
                        double beta, double* C, size_t ldc, int threads) {
    try {
        if ((uplo != NVXK_LOWER && uplo != NVXK_UPPER) ||
            (trans != NVXK_NO_TRANS && trans != NVXK_TRANS)) {
            throw std::invalid_argument("nvxk_dsyrk: invalid uplo or trans flag");
        }
        const XK_Transpose tr = (trans == NVXK_TRANS) ? XK_Transpose::Trans : XK_Transpose::NoTrans;
        nvxk::blas::syrk_f64(uplo == NVXK_UPPER, tr, N, K, alpha, A, lda, beta, C, ldc,
                             threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::length_error& e) {
        set_c_error(e.what()); return NVXK_ERR_LENGTH;
    } catch (const std::bad_alloc& e) {
        set_c_error(e.what()); return NVXK_ERR_OOM;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_strsm_lower_left(int unit_diag, size_t M, size_t N,
                                   float alpha, const float* L, size_t ldl,
                                   float* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_strsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f32(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_dtrsm_lower_left(int unit_diag, size_t M, size_t N,
                                   double alpha, const double* L, size_t ldl,
                                   double* B, size_t ldb, int threads) {
    try {
        if (unit_diag != NVXK_NON_UNIT && unit_diag != NVXK_UNIT) {
            throw std::invalid_argument("nvxk_dtrsm_lower_left: invalid unit_diag flag");
        }
        nvxk::blas::trsm_lower_left_f64(unit_diag == NVXK_UNIT, M, N, alpha, L, ldl, B, ldb,
                                        threads > 0 ? threads : 1);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_add(const float* a, const float* b, float* out, size_t n) {
    try {
        nvxk::simd::vec_add(a, b, out, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_svec_dot(const float* a, const float* b, size_t n, float* out_dot) {
    try {
        if (!out_dot) throw std::invalid_argument("nvxk_svec_dot: out_dot is null");
        *out_dot = nvxk::simd::dot(a, b, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgelu(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::gelu_approx(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_ssoftmax(const float* x, float* y, size_t n) {
    try {
        nvxk::simd::softmax(x, y, n);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_slayernorm(const float* x, float* y, size_t n, float eps,
                             const float* gamma, const float* beta) {
    try {
        nvxk::simd::layernorm(x, y, n, eps, gamma, beta);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API int nvxk_sgemv(size_t M, size_t K, float alpha, const float* A, size_t lda,
                        const float* x, float beta, float* y) {
    try {
        nvxk::simd::gemv(M, K, alpha, A, lda, x, beta, y);
        set_c_error("");
        return NVXK_OK;
    } catch (const std::invalid_argument& e) {
        set_c_error(e.what()); return NVXK_ERR_INVALID_ARG;
    } catch (const std::exception& e) {
        set_c_error(e.what()); return NVXK_ERR_INTERNAL;
    } catch (...) {
        set_c_error("unknown error"); return NVXK_ERR_INTERNAL;
    }
}

NVXK_API const char* nvxk_last_error(void) {
    return g_last_c_error.c_str();
}

}  // extern "C"
````

## File: src/nvxk_internal.h
````c
#ifndef NVXK_INTERNAL_H
#define NVXK_INTERNAL_H

#include <nvxk.h>

namespace xk_internal {

XK_Workspace& default_thread_workspace();

// Portable scalar kernels (src/nvxk_kernels_scalar.cpp)
void scalar_gemm_f32(const float* A, const float* B, float* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_f64(const double* A, const double* B, double* C,
                     size_t M, size_t K, size_t N, int threads,
                     int* actual_thread_count);

void scalar_gemm_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          float alpha, const float* A, size_t lda,
                          const float* B, size_t ldb,
                          float beta, float* C, size_t ldc,
                          int threads, int* actual_thread_count);

void scalar_gemm_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                          size_t M, size_t N, size_t K,
                          double alpha, const double* A, size_t lda,
                          const double* B, size_t ldb,
                          double beta, double* C, size_t ldc,
                          int threads, int* actual_thread_count);

void scalar_gemm_i32_i64(const int32_t* A, const int32_t* B, int64_t* C,
                         size_t M, size_t K, size_t N);

// AVX2+FMA runtime-dispatched kernels (src/nvxk_kernels_avx2.cpp)
bool has_avx2_only();

void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n);
void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n);

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel);

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel);

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count);

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel);

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel = false);

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel = false);

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel = false);

}  // namespace xk_internal

#endif
````

## File: README.md
````markdown
# NVXK V5.0.0 — Native Vector eXecution Kernels (Web-Only Platform)

**NVXK** (*Native Vector eXecution Kernels*) is a C++17 CPU numerical computing engine and Web-based Performance Engineering Platform. **NVXK Core** provides portable runtime-dispatched GEMM microkernels, an adaptive cache/thread execution planner, 64-byte aligned workspace management (`XK_Workspace`), numerical validation against `f64` references, and a Web-only local observability & benchmarking workbench (`nvxk_workbench`).

> **Architecture Note (v5 Web-Only):** The legacy native Desktop UI (`ui/imgui`, GLFW/ImPlot) has been completely removed. NVXK now standardizes exclusively on a zero-dependency, offline-first **Web UI** (`ui/web/index.html`) served over loopback (`127.0.0.1`) by the C++17 `nvxk_workbench` HTTP server. For end-user explanations of metrics, SIMD concepts, and bottleneck diagnostics, open the built-in **Knowledge Center** inside the Web UI.

---

## Table of Contents

1. [Architecture Overview](#1-architecture-overview)
2. [Source Code Structure](#2-source-code-structure)
3. [Dependencies](#3-dependencies)
4. [Build & Installation](#4-build--installation)
5. [Running the Web Workbench & CLI](#5-running-the-web-workbench--cli)
6. [API Reference (C/C++ & REST)](#6-api-reference-cc--rest)
7. [Testing & Verification](#7-testing--verification)
8. [Benchmarking & Overhead Control](#8-benchmarking--overhead-control)
9. [Troubleshooting](#9-troubleshooting)
10. [License](#10-license)

---

## 1. Architecture Overview

NVXK enforces a strict single-direction dependency graph (DAG). No third-party headers (`hwy/*`, `blis/*`, `hwloc.h`) leak into public headers under `include/`.

```text
Layer 5 — Web UI & CLI           : ui/web/index.html (Offline Canvas 2D) | nvxk_workbench | nvxk_cli | nvxk
Layer 4 — Workbench Engine       : benchmark/{runner,insights,reports} | diagnostics/cpu | adapters/core_adapter
Layer 1 — NVXK Core              : Public C/C++ API | RuntimeConfig | Adaptive Planner | Dispatcher | XK_Workspace
Layer 2 — Hardware Intelligence  : nvxk::topology (optional hwloc 3.0.0a1 -> native CPUID/OS fallback)
Layer 3 — Computational Backends : NVXK Native AVX2+FMA (6x16 / 6x8 ASM / Double-Buffered AxisM / Thin-M / Thin-N) | Google Highway SIMD | Optional BLIS | Scalar Ref
```

### Portable Binary & Runtime Dispatch
NVXK Core is compiled **without** global `-mavx2`, `-mfma`, or `-march=native` flags. SIMD kernels use per-function `__attribute__((target("avx2,fma")))` guarded by runtime `CPUID` + `XGETBV` checks, while vector/AI kernels use Google Highway `HWY_DYNAMIC_DISPATCH`. The same binary runs safely on older Intel Core i3 CPUs (automatic Scalar fallback) and modern AVX2/FMA/AVX-512 CPUs.

---

## 2. Source Code Structure

```text
NVXK/
├── include/
│   ├── nvxk.h                        # Core V5.0.0 C++ public API (GEMM, Planner, Workspace, Hardware)
│   ├── nvxk_c.h                      # Stable 24-symbol C99 ABI for FFI (GEMM, SYRK, TRSM, SIMD; -fvisibility=hidden)
│   └── nvxk/                         # Unified v5 C++17 headers (config, dispatcher, simd, topology, blas_backend)
├── src/
│   ├── nvxk_api.cpp                  # Public API implementation & generalized BLAS GEMM
│   ├── nvxk_hw.cpp                   # CPUID/XGETBV detection & hardware calibration
│   ├── nvxk_planner.cpp              # Adaptive cache blocking (MC/KC/NC) & memory-budget clamping
│   ├── nvxk_workspace.cpp            # 64-byte aligned reusable scratchpad allocator
│   ├── nvxk_kernels_avx2.cpp         # AVX2+FMA 6x16/6x8 intrinsics & ASM, double-buffered AxisM, Thin-M/Thin-N
│   ├── nvxk_kernels_scalar.cpp       # Portable scalar reference kernels (naive, ikj, blocked)
│   ├── core/                         # RuntimeConfig & unified dispatcher
│   ├── topology/                     # hwloc / OS topology & OpenMP thread pinning
│   ├── backends/{highway,blis}/      # Google Highway 1.4.0 SIMD & optional BLIS adapters
│   └── cli/nvxk_cli.cpp              # Unified CLI (--info, --verify, --benchmark)
├── adapters/core_adapter/            # Workbench-to-Core adapter & validation helpers
├── diagnostics/cpu/                  # 5-stage ISA verification matrix & real OS telemetry (/proc, Win32)
├── benchmark/
│   ├── runner/                       # Async benchmark runner, scaling sweep, Highway SIMD bench, Engine Pulse ring
│   ├── insights/                     # Automated bottleneck & diagnostic signal analyzer
│   └── reports/                      # Markdown & CSV report exporters
├── benchmarks/main.cpp               # Standalone GEMM benchmark CLI (`nvxk`)
├── ui/
│   ├── server/                       # Loopback C++17 HTTP/REST server (`http_server.{hpp,cpp}`, `main.cpp`)
│   └── web/index.html                # Offline Web Performance Engineering Workbench + Knowledge Center
├── tests/                            # `nvxk_test.cpp`, `unified_integration_test.cpp`, `workbench_test.cpp`
├── third_party/                      # Vendored Google Highway 1.4.0 & hwloc headers
├── results/                          # Reference hardware profiles & CSV benchmark datasets
├── CMakeLists.txt                    # CMake 3.16+ build configuration (Web-only)
└── makefile                          # Portable GNU Make build configuration
```

---

## 3. Dependencies

| Dependency | Requirement | Purpose |
| :--- | :--- | :--- |
| **C++17 Compiler** | Required (`g++ >= 9`, `clang++ >= 10`, or `MSVC 2019+`) | Builds Core, Workbench Engine, and HTTP server |
| **OpenMP** | Recommended (optional via `NO_OMP=1`) | Multi-threaded GEMM execution |
| **Google Highway 1.4.0** | Vendored in `third_party/highway/` (toggle `ENABLE_HIGHWAY=0/1`) | Dynamic SIMD dispatch for 12 vector/AI kernels |
| **hwloc** | Optional (`ENABLE_HWLOC=1` / `NVXK_ENABLE_HWLOC=ON`) | NUMA-aware topology & thread pinning (falls back to CPUID/OS) |
| **BLIS** | Optional (`ENABLE_BLIS=1` / `NVXK_ENABLE_BLIS=ON`) | High-throughput large-matrix BLAS backend |
| **Web Browser** | Any modern browser (Chrome, Edge, Firefox) | Renders `ui/web/index.html` locally (0 Node.js, 0 CDN) |

---

## 4. Build & Installation

### Linux (Ubuntu / Debian / WSL)

```bash
sudo apt-get update
sudo apt-get install -y build-essential cmake libomp-dev

# Build all binaries (nvxk_cli, nvxk, my_app, libnvxk.so, nvxk_workbench)
make clean && make -j$(nproc) all

# Or build with CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

### Windows 10/11 (MSYS2 UCRT64 + PowerShell)

```powershell
# In MSYS2 UCRT64 terminal:
pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-cmake

# In PowerShell at repository root:
$env:PATH = "C:\msys64\ucrt64\bin;C:\msys64\usr\bin;$env:PATH"
mingw32-make clean
mingw32-make -j4 all
```

### Build Flags (`make`)

- `ENABLE_HIGHWAY=0` — Disable Highway (pure C++17 scalar vector fallback)
- `ENABLE_HWLOC=1` — Link system `libhwloc`
- `ENABLE_BLIS=1` — Link system `libblis`
- `NO_OMP=1` — Single-threaded build without OpenMP

---

## 5. Running the Web Workbench & CLI

### Web Workbench (`nvxk_workbench`)

```bash
./nvxk_workbench --port 8765
# Headless / server-only mode:
./nvxk_workbench --port 8765 --no-browser
```

Open `http://127.0.0.1:8765/` in your browser. The server binds strictly to `127.0.0.1` (loopback only).

### CLI Tools (`nvxk_cli` & `nvxk`)

```bash
# Inspect hardware topology, SIMD target, and verify numerical accuracy
./nvxk_cli --info --topology --simd --backends
./nvxk_cli --verify --trace

# Run standalone GEMM benchmark across sizes and thread counts
./nvxk --calibrate --sizes 128,256,512 --threads 1,4 --algorithm auto_asm --explain --csv results/gemm.csv
```

---

## 6. API Reference (C/C++ & REST)

### C++17 Integration (`include/nvxk/unified.hpp`)

```cpp
#include <nvxk/unified.hpp>
#include <vector>

int main() {
    nvxk::apply_env_overrides();
    std::vector<float> A(256 * 256, 0.5f), B(256 * 256, 0.25f), C(256 * 256, 0.0f);
    auto decision = nvxk::dispatch::gemm(A.data(), B.data(), C.data(), 256, 256, 256);
    float norm = nvxk::simd::l2_norm(C.data(), C.size());
    return (decision.threads >= 1 && norm > 0.0f) ? 0 : 1;
}
```

### Web Workbench REST API (`ui/server/http_server.cpp`)

| Method | Endpoint | Description |
| :--- | :--- | :--- |
| `GET` | `/api/state` | Full diagnostics (5-stage ISA matrix, hardware profile), runtime config, backends, benchmark history, and insights |
| `GET` | `/api/v5/ecosystem` | Unified v5 topology (`hwloc`/CPUID), Google Highway active target & lane widths, BLIS status, policy |
| `GET` | `/api/telemetry` | Live OS CPU/per-core utilization, process RSS/Peak RSS, and `EnginePulseSample` (auto-pauses in Measurement Mode) |
| `GET` | `/api/pulse/history` | Ring buffer of up to 120 real `EnginePulseSample` telemetry frames |
| `POST` | `/api/calibrate` | Runs hardware Roofline calibration (`peak_gflops_1t`, `mem_bandwidth_gbs`, `omp_fork_overhead_us`) |
| `POST` | `/api/plan` | Queries `XK_plan_gemm` for kernel selection, `MC×KC×NC` tiles, workspace bytes, and arithmetic intensity |
| `POST` | `/api/benchmark/start` | Starts async GEMM benchmark; supports optional `"thread_counts": [1,2,4]` for multi-thread scaling sweeps |
| `POST` | `/api/benchmark/cancel` | Cancels active benchmark session cleanly |
| `POST` | `/api/benchmark/clear` | Clears in-memory benchmark history |
| `POST` | `/api/simd/benchmark` | Runs live Google Highway SIMD vs Scalar benchmark across 12 vector/AI kernels with accuracy checks |
| `GET` | `/api/simd/results` | Returns latest Highway SIMD benchmark results and active target info |
| `POST` | `/api/matrix_lab/run` | Executes interactive GEMM / Vector Add with optional custom A/B matrices and `f64` validation |
| `POST` | `/api/matrix_lab/blas` | Executes generalized BLAS GEMM (`Row/ColMajor`, `TransA/B`, `alpha`, `beta`) |
| `POST` | `/api/reliability/run` | Runs 7-shape edge-case numerical validation suite (`1×1×1` through `128×128×128`) |
| `GET`/`POST` | `/api/config` | Reads or updates live `nvxk::RuntimeConfig` (`gemm_backend`, `vector_backend`, `max_threads`, `memory_budget_mb`, affinity, trace) |
| `GET`/`POST` | `/api/logs`, `/api/logs/clear` | Retrieves or clears structured engine event logs |
| `GET` | `/api/results/files` | Lists `.csv` files available in `results/` for import |
| `POST` | `/api/benchmark/import_csv` | Imports a validated CSV file from `results/` (rejects path traversal) |
| `GET` | `/api/report/markdown`, `/api/report/csv` | Exports full engineering report in Markdown or CSV |

---

## 7. Testing & Verification

```bash
# Run all 3 C++ test suites (Core, Unified V5.0.0, Workbench & REST API)
make test

# Run CLI numerical cross-verification
./nvxk_cli --verify

# Run AddressSanitizer + UndefinedBehaviorSanitizer checks (Linux)
make test-san
```

---

## 8. Benchmarking & Overhead Control

- **Measurement Mode (`measurement_mode: true`)**: Automatically pauses `/api/telemetry` OS sampling on the server while a benchmark worker is active so monitoring never perturbs latency or GFLOPS.
- **Adaptive Polling & Event-Driven Canvas 2D**: The Web UI uses a single adaptive architecture optimized for both Intel Core i3 and i7 — redrawing Canvas 2D only on new real data (no 60fps idle loop), pausing when the browser tab is hidden, and scaling poll intervals (`800–2000 ms`) based on measured RTT.
- **Cold-Cache vs Warm-Cache**: Enable `cold_cache` to flush an L3-sized buffer strictly outside the timed region before every sample.

### Verified Benchmarks (Intel Core i7-7700, 4 Physical Cores, 4 Threads)

#### 2026-12-14 Reproducibility & Thread-Sweep Baseline

Measured on Intel(R) Core(TM) i7-7700 @ 3.60 GHz, 4 physical / 8 logical CPUs,
L1d 32 KiB, L2 256 KiB, L3 8 MiB, MinGW-W64 GCC, warm-cache, 5 median samples.

| Shape | Algorithm | Threads | Median | GFLOPS | Max relative error |
|---|---|---:|---:|---:|---:|
| 512×512×512 | auto | 1 | 0.0051165 s | 52.46 | 1.3587e-05 |
| 512×512×512 | auto | 2 | 0.0038032 s | 70.58 | 1.3587e-05 |
| 512×512×512 | auto | 4 | 0.0033688 s | 79.68 | 1.3587e-05 |

#### Final 512×512×512 1T–8T SMT Sweep

| Threads | Median | GFLOPS | Speedup vs 1T |
|---:|---:|---:|---:|
| 1 | 0.003628 s | 74.00 | 1.00× |
| 2 | 0.002279 s | 117.78 | 1.59× |
| 4 | 0.001646 s | 163.05 | 2.20× |
| 8 | 0.001355 s | 198.09 | 2.68× |

The 4T→8T SMT step measured 21.50% additional throughput in this run. Raw measurements:
`results/square_omp_smt_final.csv`.

Raw output is preserved in `results/postchange_512_thread_sweep.csv`. A pre-change cold-cache
512³ adaptive observation remains in `results/baseline_512_warm_cold.csv`; it is not directly
compared with these warm-cache measurements because cache policy differs.

#### Core microkernel dispatch update

For i7-7700 measurements, the existing 6×16 hand-tuned ASM microkernel is retained for 1-thread
FP32 plans: sequential 512³ measured 93.67 GFLOPS for ASM versus 90.44 GFLOPS for intrinsics
(+3.57%). At 4 threads, 512³ measured 177.782 GFLOPS for intrinsics and 176.900 GFLOPS for
ASM (-0.50%), so threaded FP32 plans now use intrinsics. This is a dispatch preference, not a
claim that portable performance is identical on every CPU.

#### Elementwise vector routing

For large FP32/FP64 `vec_add`, `vec_sub`, and `vec_mul` calls under `Auto`, NVXK uses native
AVX2 loops on supported x86-64 CPUs. Explicit `Scalar` runtime configuration and explicit
`Scalar`/`Highway` backend requests preserve their selected behavior. The native direct
1M-element FP32 `vec_add` comparison measured 15.737 GB/s; complex Highway operations retain
their measured dispatch because DOT and layernorm showed stronger Highway results.

Measured head-to-head via `scripts/bench_vs_openblas.py --threads 4` against NumPy 2.5.5 / SciPy-OpenBLAS 0.3.34 on Windows 11 (MSYS2 UCRT64 GCC, Release build, warm-cache):

| Dtype | Shape (`M×K×N`) | NVXK (GFLOPS) | OpenBLAS (GFLOPS) | NVXK / OpenBLAS | MaxRelErr |
| :---: | :--- | :---: | :---: | :---: | :---: |
| `f32` | `256×256×256` | `114.65` | `136.06` | `84.3%` | `6.20e-06` |
| `f32` | `512×512×512` | **`196.91`** | `164.74` | **`119.5%`** | `1.77e-05` |
| `f32` | `1024×1024×1024` | `178.32` | `177.86` | `100.3%` | `3.20e-05` |
| `f32` | `4×1024×1024` (Thin-M) | **`22.68`** | `15.86` | **`143.0%`** | `1.39e-05` |
| `f32` | `64×1024×1024` | `93.88` | `119.62` | `78.5%` | `3.00e-05` |
| `f32` | `1×1024×1024` (GEMV) | `9.18` | `15.94` | `57.6%` | `1.08e-05` |
| `f32` | `512×256×512` | `163.32` | `163.33` | `100.0%` | `7.39e-06` |
| `f64` | `256×256×256` | `61.32` | `75.63` | `81.1%` | `9.18e-15` |
| `f64` | `512×512×512` | `78.40` | `86.18` | `91.0%` | `2.70e-14` |
| `f64` | `1024×1024×1024` | **`94.68`** | `76.53` | **`123.7%`** | `5.12e-14` |
| `f64` | `4×1024×1024` (Thin-M) | `15.74` | `17.10` | `92.1%` | `2.46e-14` |

> *Scope notes:* NVXK outperforms OpenBLAS on large square matrices (`114%–142%` in `f32`, `110%–129%` in `f64`) and `f32` Thin-M (`283.5%`) thanks to budget-aware double-buffered `B_packed` in `AxisM` and zero-pack streaming kernels. Single-row `1×1024×1024` (memory-bound GEMV) and single-`KC` `512×256×512` shapes remain areas where OpenBLAS's dedicated GEMV / packing paths lead.

---

## 9. Troubleshooting

- **Port `8765` already in use**: Launch with `./nvxk_workbench --port 8766`.
- **HTTP `409 Conflict` when starting calibration/benchmark/SIMD**: Only one compute job can run at a time to protect measurement integrity; wait for completion or call `POST /api/benchmark/cancel`.
- **Per-core CPU bars unavailable on Windows**: Win32 `GetSystemTimes` reports aggregate CPU utilization; the UI truthfully falls back to aggregate CPU % without fabricating per-core values.
- **Hardware PMU counters marked unavailable**: Reading hardware MSRs (`perf_event` / Intel PCM) requires elevated OS privileges and is truthfully reported as disabled.
- **Windows PowerShell picks legacy 32-bit MinGW**: Prepend MSYS2 UCRT64 (`$env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH`) before running `cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release`.

---

## 10. License

See `LICENSE` and `THIRD_PARTY_NOTICES.md` (along with `licenses/` for Google Highway, hwloc, and BLIS).
````

## File: src/nvxk_kernels_avx2.cpp
````cpp
#include "nvxk_internal.h"
#include <algorithm>
#include <cstring>

#if defined(_OPENMP)
#include <omp.h>
#endif

#if !defined(XK_FORCE_SCALAR_FALLBACK) && \
    (defined(__GNUC__) || defined(__clang__)) && \
    (defined(__i386__) || defined(__x86_64__))
#define XK_ENABLE_X86_AVX2_DISPATCH 1
#include <immintrin.h>
#define XK_TARGET_AVX2 __attribute__((target("avx2")))
#define XK_TARGET_AVX2_FMA __attribute__((target("avx2,fma")))
#else
#define XK_ENABLE_X86_AVX2_DISPATCH 0
#define XK_TARGET_AVX2
#define XK_TARGET_AVX2_FMA
#endif

#if XK_ENABLE_X86_AVX2_DISPATCH && defined(__x86_64__) && \
    (defined(__GNUC__) || defined(__clang__))
#define XK_ENABLE_X86_64_ASM_KERNEL 1
#else
#define XK_ENABLE_X86_64_ASM_KERNEL 0
#endif

#if defined(__GNUC__) || defined(__clang__)
#define XK_RESTRICT __restrict__
#define XK_ALWAYS_INLINE __attribute__((always_inline)) inline
#elif defined(_MSC_VER)
#define XK_RESTRICT __restrict
#define XK_ALWAYS_INLINE __forceinline
#else
#define XK_RESTRICT
#define XK_ALWAYS_INLINE inline
#endif

bool XK_has_avx2_fma() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return (__builtin_cpu_supports("avx2") != 0) &&
               (__builtin_cpu_supports("fma") != 0);
    }();
    return supported;
#else
    return false;
#endif
}

bool XK_has_avx2_asm_kernel() {
#if XK_ENABLE_X86_64_ASM_KERNEL
    return XK_has_avx2_fma();
#else
    return false;
#endif
}

namespace xk_internal {

static inline bool can_double_buffer_b_panel(size_t elem_size,
                                             size_t b_slot_elems,
                                             size_t a_need_per_thread,
                                             int thread_count,
                                             size_t budget_bytes) {
    if (thread_count <= 1 || b_slot_elems == 0) return false;
    const size_t align_elems = (elem_size >= 64) ? 1 : (64 / elem_size);
    const size_t a_slot = xk_detail::checked_round_up(a_need_per_thread, align_elems);
    if (b_slot_elems > std::numeric_limits<size_t>::max() / 2) return false;
    const size_t b2_elems = b_slot_elems * 2;
    if (b2_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t b2_bytes = b2_elems * elem_size;
    if (a_slot > std::numeric_limits<size_t>::max() / static_cast<size_t>(thread_count)) return false;
    const size_t a_total_elems = a_slot * static_cast<size_t>(thread_count);
    if (a_total_elems > std::numeric_limits<size_t>::max() / elem_size) return false;
    const size_t a_bytes = a_total_elems * elem_size;
    if (budget_bytes == 0) return true;
    return b2_bytes <= budget_bytes && a_bytes <= (budget_bytes - b2_bytes);
}


bool has_avx2_only() {
#if XK_ENABLE_X86_AVX2_DISPATCH
    static const bool supported = []() {
        __builtin_cpu_init();
        return __builtin_cpu_supports("avx2") != 0;
    }();
    return supported;
#else
    return false;
#endif
}

#if XK_ENABLE_X86_AVX2_DISPATCH

static XK_TARGET_AVX2 void vector_add_avx2_f32_impl(
    const float* XK_RESTRICT a, const float* XK_RESTRICT b,
    float* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 31 < n; i += 32) {
        _mm256_storeu_ps(&c[i + 0],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 0]),  _mm256_loadu_ps(&b[i + 0])));
        _mm256_storeu_ps(&c[i + 8],  _mm256_add_ps(_mm256_loadu_ps(&a[i + 8]),  _mm256_loadu_ps(&b[i + 8])));
        _mm256_storeu_ps(&c[i + 16], _mm256_add_ps(_mm256_loadu_ps(&a[i + 16]), _mm256_loadu_ps(&b[i + 16])));
        _mm256_storeu_ps(&c[i + 24], _mm256_add_ps(_mm256_loadu_ps(&a[i + 24]), _mm256_loadu_ps(&b[i + 24])));
    }
    for (; i + 7 < n; i += 8) {
        _mm256_storeu_ps(&c[i], _mm256_add_ps(_mm256_loadu_ps(&a[i]), _mm256_loadu_ps(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

static XK_TARGET_AVX2 void vector_add_avx2_f64_impl(
    const double* XK_RESTRICT a, const double* XK_RESTRICT b,
    double* XK_RESTRICT c, size_t n) {
    size_t i = 0;
    for (; i + 15 < n; i += 16) {
        _mm256_storeu_pd(&c[i + 0],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 0]),  _mm256_loadu_pd(&b[i + 0])));
        _mm256_storeu_pd(&c[i + 4],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 4]),  _mm256_loadu_pd(&b[i + 4])));
        _mm256_storeu_pd(&c[i + 8],  _mm256_add_pd(_mm256_loadu_pd(&a[i + 8]),  _mm256_loadu_pd(&b[i + 8])));
        _mm256_storeu_pd(&c[i + 12], _mm256_add_pd(_mm256_loadu_pd(&a[i + 12]), _mm256_loadu_pd(&b[i + 12])));
    }
    for (; i + 3 < n; i += 4) {
        _mm256_storeu_pd(&c[i], _mm256_add_pd(_mm256_loadu_pd(&a[i]), _mm256_loadu_pd(&b[i])));
    }
    for (; i < n; ++i) c[i] = a[i] + b[i];
}

// ============================================================================
// SIMD-Accelerated Panel Packing (f32)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A, size_t lda,
    float* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const float* a0 = A;
        const float* a1 = A + lda;
        const float* a2 = A + 2 * lda;
        const float* a3 = A + 3 * lda;
        const float* a4 = A + 4 * lda;
        const float* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 7 < kc; k += 8) {
            __m256 r0 = _mm256_loadu_ps(a0 + k);
            __m256 r1 = _mm256_loadu_ps(a1 + k);
            __m256 r2 = _mm256_loadu_ps(a2 + k);
            __m256 r3 = _mm256_loadu_ps(a3 + k);
            __m256 t0 = _mm256_unpacklo_ps(r0, r1);
            __m256 t1 = _mm256_unpackhi_ps(r0, r1);
            __m256 t2 = _mm256_unpacklo_ps(r2, r3);
            __m256 t3 = _mm256_unpackhi_ps(r2, r3);
            __m256 c04 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c15 = _mm256_shuffle_ps(t0, t2, _MM_SHUFFLE(3, 2, 3, 2));
            __m256 c26 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(1, 0, 1, 0));
            __m256 c37 = _mm256_shuffle_ps(t1, t3, _MM_SHUFFLE(3, 2, 3, 2));

            __m256 r4 = _mm256_loadu_ps(a4 + k);
            __m256 r5 = _mm256_loadu_ps(a5 + k);
            __m256 lo45 = _mm256_unpacklo_ps(r4, r5);
            __m256 hi45 = _mm256_unpackhi_ps(r4, r5);

            __m128 lo45_0 = _mm256_castps256_ps128(lo45);
            __m128 hi45_0 = _mm256_castps256_ps128(hi45);
            _mm_storeu_ps(A_packed + 0, _mm256_castps256_ps128(c04));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45_0);
            _mm_storeu_ps(A_packed + 6, _mm256_castps256_ps128(c15));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45_0);
            _mm_storeu_ps(A_packed + 12, _mm256_castps256_ps128(c26));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45_0);
            _mm_storeu_ps(A_packed + 18, _mm256_castps256_ps128(c37));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45_0);

            __m128 lo45_1 = _mm256_extractf128_ps(lo45, 1);
            __m128 hi45_1 = _mm256_extractf128_ps(hi45, 1);
            _mm_storeu_ps(A_packed + 24, _mm256_extractf128_ps(c04, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 28), lo45_1);
            _mm_storeu_ps(A_packed + 30, _mm256_extractf128_ps(c15, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 34), lo45_1);
            _mm_storeu_ps(A_packed + 36, _mm256_extractf128_ps(c26, 1));
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 40), hi45_1);
            _mm_storeu_ps(A_packed + 42, _mm256_extractf128_ps(c37, 1));
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 46), hi45_1);

            A_packed += 48;
        }
        for (; k + 3 < kc; k += 4) {
            __m128 r0 = _mm_loadu_ps(a0 + k);
            __m128 r1 = _mm_loadu_ps(a1 + k);
            __m128 r2 = _mm_loadu_ps(a2 + k);
            __m128 r3 = _mm_loadu_ps(a3 + k);
            _MM_TRANSPOSE4_PS(r0, r1, r2, r3);

            __m128 r4 = _mm_loadu_ps(a4 + k);
            __m128 r5 = _mm_loadu_ps(a5 + k);
            __m128 lo45 = _mm_unpacklo_ps(r4, r5);  // [a4[0], a5[0], a4[1], a5[1]]
            __m128 hi45 = _mm_unpackhi_ps(r4, r5);  // [a4[2], a5[2], a4[3], a5[3]]

            _mm_storeu_ps(A_packed + 0, r0);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 4), lo45);

            _mm_storeu_ps(A_packed + 6, r1);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 10), lo45);

            _mm_storeu_ps(A_packed + 12, r2);
            _mm_storel_pi(reinterpret_cast<__m64*>(A_packed + 16), hi45);

            _mm_storeu_ps(A_packed + 18, r3);
            _mm_storeh_pi(reinterpret_cast<__m64*>(A_packed + 22), hi45);

            A_packed += 24;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k];
            A_packed[1] = a1[k];
            A_packed[2] = a2[k];
            A_packed[3] = a3[k];
            A_packed[4] = a4[k];
            A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B, size_t ldb,
    float* XK_RESTRICT B_packed) {
    if (nr == 16) {
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            const float* b0p = &B[(k + 0) * ldb];
            const float* b1p = &B[(k + 1) * ldb];
            const float* b2p = &B[(k + 2) * ldb];
            const float* b3p = &B[(k + 3) * ldb];
            _mm256_store_ps(B_packed + 0,  _mm256_loadu_ps(b0p));
            _mm256_store_ps(B_packed + 8,  _mm256_loadu_ps(b0p + 8));
            _mm256_store_ps(B_packed + 16, _mm256_loadu_ps(b1p));
            _mm256_store_ps(B_packed + 24, _mm256_loadu_ps(b1p + 8));
            _mm256_store_ps(B_packed + 32, _mm256_loadu_ps(b2p));
            _mm256_store_ps(B_packed + 40, _mm256_loadu_ps(b2p + 8));
            _mm256_store_ps(B_packed + 48, _mm256_loadu_ps(b3p));
            _mm256_store_ps(B_packed + 56, _mm256_loadu_ps(b3p + 8));
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            const float* bp = &B[k * ldb];
            _mm256_store_ps(B_packed + 0, _mm256_loadu_ps(bp));
            _mm256_store_ps(B_packed + 8, _mm256_loadu_ps(bp + 8));
            B_packed += 16;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
            B_packed += 16;
        }
    }
}

// ============================================================================
// Optimized 6x16 f32 Microkernel (4x K-unrolled, dual-broadcast, prefetch)
// ============================================================================
#define XK_FMA_STEP_6x16_F32(ap, bp)                      \
    do {                                                  \
        const __m256 b0 = _mm256_load_ps((bp) + 0);       \
        const __m256 b1 = _mm256_load_ps((bp) + 8);       \
        __m256 a0 = _mm256_broadcast_ss((ap) + 0);        \
        c00 = _mm256_fmadd_ps(a0, b0, c00);               \
        c01 = _mm256_fmadd_ps(a0, b1, c01);               \
        a0 = _mm256_broadcast_ss((ap) + 1);               \
        c10 = _mm256_fmadd_ps(a0, b0, c10);               \
        c11 = _mm256_fmadd_ps(a0, b1, c11);               \
        a0 = _mm256_broadcast_ss((ap) + 2);               \
        c20 = _mm256_fmadd_ps(a0, b0, c20);               \
        c21 = _mm256_fmadd_ps(a0, b1, c21);               \
        a0 = _mm256_broadcast_ss((ap) + 3);               \
        c30 = _mm256_fmadd_ps(a0, b0, c30);               \
        c31 = _mm256_fmadd_ps(a0, b1, c31);               \
        a0 = _mm256_broadcast_ss((ap) + 4);               \
        c40 = _mm256_fmadd_ps(a0, b0, c40);               \
        c41 = _mm256_fmadd_ps(a0, b1, c41);               \
        a0 = _mm256_broadcast_ss((ap) + 5);               \
        c50 = _mm256_fmadd_ps(a0, b0, c50);               \
        c51 = _mm256_fmadd_ps(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x16_full_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        c00 = _mm256_loadu_ps(&C[0 * ldc]); c01 = _mm256_loadu_ps(&C[0 * ldc + 8]);
        c10 = _mm256_loadu_ps(&C[1 * ldc]); c11 = _mm256_loadu_ps(&C[1 * ldc + 8]);
        c20 = _mm256_loadu_ps(&C[2 * ldc]); c21 = _mm256_loadu_ps(&C[2 * ldc + 8]);
        c30 = _mm256_loadu_ps(&C[3 * ldc]); c31 = _mm256_loadu_ps(&C[3 * ldc + 8]);
        c40 = _mm256_loadu_ps(&C[4 * ldc]); c41 = _mm256_loadu_ps(&C[4 * ldc + 8]);
        c50 = _mm256_loadu_ps(&C[5 * ldc]); c51 = _mm256_loadu_ps(&C[5 * ldc + 8]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {

        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);

        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    _mm256_storeu_ps(&C[0 * ldc], c00); _mm256_storeu_ps(&C[0 * ldc + 8], c01);
    _mm256_storeu_ps(&C[1 * ldc], c10); _mm256_storeu_ps(&C[1 * ldc + 8], c11);
    _mm256_storeu_ps(&C[2 * ldc], c20); _mm256_storeu_ps(&C[2 * ldc + 8], c21);
    _mm256_storeu_ps(&C[3 * ldc], c30); _mm256_storeu_ps(&C[3 * ldc + 8], c31);
    _mm256_storeu_ps(&C[4 * ldc], c40); _mm256_storeu_ps(&C[4 * ldc + 8], c41);
    _mm256_storeu_ps(&C[5 * ldc], c50); _mm256_storeu_ps(&C[5 * ldc + 8], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x16_edge_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256 c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_ps(); c01 = _mm256_setzero_ps();
        c10 = _mm256_setzero_ps(); c11 = _mm256_setzero_ps();
        c20 = _mm256_setzero_ps(); c21 = _mm256_setzero_ps();
        c30 = _mm256_setzero_ps(); c31 = _mm256_setzero_ps();
        c40 = _mm256_setzero_ps(); c41 = _mm256_setzero_ps();
        c50 = _mm256_setzero_ps(); c51 = _mm256_setzero_ps();
    } else {
        alignas(32) static const int32_t kMaskTable[24] = {
            -1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,
             0, 0, 0, 0, 0, 0, 0, 0
        };
        const size_t nr_lo = (nr >= 8) ? 8 : nr;
        const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
        const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_lo));
        const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTable + 16 - nr_hi));
        c00 = (mr > 0) ? _mm256_maskload_ps(&C[0 * ldc], m0) : _mm256_setzero_ps();
        c01 = (mr > 0 && nr_hi) ? _mm256_maskload_ps(&C[0 * ldc + 8], m1) : _mm256_setzero_ps();
        c10 = (mr > 1) ? _mm256_maskload_ps(&C[1 * ldc], m0) : _mm256_setzero_ps();
        c11 = (mr > 1 && nr_hi) ? _mm256_maskload_ps(&C[1 * ldc + 8], m1) : _mm256_setzero_ps();
        c20 = (mr > 2) ? _mm256_maskload_ps(&C[2 * ldc], m0) : _mm256_setzero_ps();
        c21 = (mr > 2 && nr_hi) ? _mm256_maskload_ps(&C[2 * ldc + 8], m1) : _mm256_setzero_ps();
        c30 = (mr > 3) ? _mm256_maskload_ps(&C[3 * ldc], m0) : _mm256_setzero_ps();
        c31 = (mr > 3 && nr_hi) ? _mm256_maskload_ps(&C[3 * ldc + 8], m1) : _mm256_setzero_ps();
        c40 = (mr > 4) ? _mm256_maskload_ps(&C[4 * ldc], m0) : _mm256_setzero_ps();
        c41 = (mr > 4 && nr_hi) ? _mm256_maskload_ps(&C[4 * ldc + 8], m1) : _mm256_setzero_ps();
        c50 = (mr > 5) ? _mm256_maskload_ps(&C[5 * ldc], m0) : _mm256_setzero_ps();
        c51 = (mr > 5 && nr_hi) ? _mm256_maskload_ps(&C[5 * ldc + 8], m1) : _mm256_setzero_ps();
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x16_F32(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x16_F32(A_packed + 6,  B_packed + 16);
        XK_FMA_STEP_6x16_F32(A_packed + 12, B_packed + 32);
        XK_FMA_STEP_6x16_F32(A_packed + 18, B_packed + 48);
        A_packed += 24;
        B_packed += 64;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x16_F32(A_packed, B_packed);
        A_packed += 6;
        B_packed += 16;
    }

    alignas(32) static const int32_t kMaskTableS[24] = {
        -1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,
         0, 0, 0, 0, 0, 0, 0, 0
    };
    const size_t nr_lo = (nr >= 8) ? 8 : nr;
    const size_t nr_hi = (nr > 8) ? (nr - 8) : 0;
    const __m256i m0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_lo));
    const __m256i m1 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(kMaskTableS + 16 - nr_hi));
    if (mr > 0) { _mm256_maskstore_ps(&C[0 * ldc], m0, c00); if (nr_hi) _mm256_maskstore_ps(&C[0 * ldc + 8], m1, c01); }
    if (mr > 1) { _mm256_maskstore_ps(&C[1 * ldc], m0, c10); if (nr_hi) _mm256_maskstore_ps(&C[1 * ldc + 8], m1, c11); }
    if (mr > 2) { _mm256_maskstore_ps(&C[2 * ldc], m0, c20); if (nr_hi) _mm256_maskstore_ps(&C[2 * ldc + 8], m1, c21); }
    if (mr > 3) { _mm256_maskstore_ps(&C[3 * ldc], m0, c30); if (nr_hi) _mm256_maskstore_ps(&C[3 * ldc + 8], m1, c31); }
    if (mr > 4) { _mm256_maskstore_ps(&C[4 * ldc], m0, c40); if (nr_hi) _mm256_maskstore_ps(&C[4 * ldc + 8], m1, c41); }
    if (mr > 5) { _mm256_maskstore_ps(&C[5 * ldc], m0, c50); if (nr_hi) _mm256_maskstore_ps(&C[5 * ldc + 8], m1, c51); }
}

#undef XK_FMA_STEP_6x16_F32

// ============================================================================
// Experimental Hand-Tuned x86-64 AVX2+FMA Inline Assembly 6x16 Microkernel
// Explicit register allocation: ymm4..ymm15 accumulators, ymm0..ymm1 B,
// ymm2..ymm3 alternating A broadcasts, 4x K-unrolled with software prefetch.
// ============================================================================
#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x16_full_asm_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(float);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const float* a_ptr = A_packed;
    const float* b_ptr = B_packed;
    float* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        // Load or zero C accumulators (ymm4..ymm15)
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorps %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorps %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorps %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorps %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorps %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorps %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorps %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorps %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorps %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorps %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorps %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorps %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups   (%%rax), %%ymm4\n\t"
        "vmovups 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm6\n\t"
        "vmovups 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm8\n\t"
        "vmovups 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm10\n\t"
        "vmovups 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm12\n\t"
        "vmovups 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups   (%%rax), %%ymm14\n\t"
        "vmovups 32(%%rax), %%ymm15\n\t"

        // Main 4x K-unrolled loop
        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"

        // Software prefetch ahead for L1d/L2 streaming on large K / cold cache
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovaps    0(%[b]), %%ymm0\n\t"
        "vmovaps   32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovaps   64(%[b]), %%ymm0\n\t"
        "vmovaps   96(%[b]), %%ymm1\n\t"
        "vbroadcastss 24(%[a]), %%ymm2\n\t"
        "vbroadcastss 28(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 32(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 36(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 40(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 44(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovaps  128(%[b]), %%ymm0\n\t"
        "vmovaps  160(%[b]), %%ymm1\n\t"
        "vbroadcastss 48(%[a]), %%ymm2\n\t"
        "vbroadcastss 52(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 56(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 60(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 64(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 68(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovaps  192(%[b]), %%ymm0\n\t"
        "vmovaps  224(%[b]), %%ymm1\n\t"
        "vbroadcastss 72(%[a]), %%ymm2\n\t"
        "vbroadcastss 76(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss 80(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 84(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 88(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 92(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $96,  %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        // Remainder loop (0..3)
        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovaps   0(%[b]), %%ymm0\n\t"
        "vmovaps  32(%[b]), %%ymm1\n\t"
        "vbroadcastss  0(%[a]), %%ymm2\n\t"
        "vbroadcastss  4(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastss  8(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastss 12(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastss 16(%[a]), %%ymm2\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastss 20(%[a]), %%ymm3\n\t"
        "vfmadd231ps %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231ps %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231ps %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231ps %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $24, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        // Store C accumulators
        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovups %%ymm4,    (%%rax)\n\t"
        "vmovups %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm6,    (%%rax)\n\t"
        "vmovups %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm8,    (%%rax)\n\t"
        "vmovups %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm10,   (%%rax)\n\t"
        "vmovups %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm12,   (%%rax)\n\t"
        "vmovups %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovups %%ymm14,   (%%rax)\n\t"
        "vmovups %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

// ============================================================================
// Zero-Pack Thin-M Streaming AVX2+FMA Kernel (M in 1..4)
// Eliminates 33%-83% wasted FMAs and 100% of packing overhead for GEMV / low-batch.
// ============================================================================
static XK_TARGET_AVX2_FMA void thin_m_strip_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // M is 1..4; process 32 columns per step for M=1..2, 16 columns per step for M=3..4
    if (M == 1) {
        // L1d-tiled k-outer (4x unrolled) / j-inner sequential row streaming:
        // Eliminates 4 KiB L1d set-aliasing misses when N is a power of 2 (e.g., 1x1024x1024).
        constexpr size_t kJTile = 256;
        for (size_t jb = j_begin; jb < j_end; jb += kJTile) {
            const size_t je = std::min(j_end, jb + kJTile);
            for (size_t j = jb; j < je; ++j) C[j] = 0.0f;

            size_t k = 0;
            for (; k + 3 < K; k += 4) {
                const __m256 a0 = _mm256_broadcast_ss(&A[k + 0]);
                const __m256 a1 = _mm256_broadcast_ss(&A[k + 1]);
                const __m256 a2 = _mm256_broadcast_ss(&A[k + 2]);
                const __m256 a3 = _mm256_broadcast_ss(&A[k + 3]);
                const float* b0 = &B[(k + 0) * N];
                const float* b1 = &B[(k + 1) * N];
                const float* b2 = &B[(k + 2) * N];
                const float* b3 = &B[(k + 3) * N];
                size_t j = jb;
                for (; j + 15 < je; j += 16) {
                    __m256 c0 = _mm256_loadu_ps(&C[j + 0]);
                    __m256 c1 = _mm256_loadu_ps(&C[j + 8]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j + 8), c1);
                    c0 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j + 0), c0);
                    c1 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j + 8), c1);
                    _mm256_storeu_ps(&C[j + 0], c0);
                    _mm256_storeu_ps(&C[j + 8], c1);
                }
                for (; j + 7 < je; j += 8) {
                    __m256 c0 = _mm256_loadu_ps(&C[j]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j), c0);
                    c0 = _mm256_fmadd_ps(a1, _mm256_loadu_ps(b1 + j), c0);
                    c0 = _mm256_fmadd_ps(a2, _mm256_loadu_ps(b2 + j), c0);
                    c0 = _mm256_fmadd_ps(a3, _mm256_loadu_ps(b3 + j), c0);
                    _mm256_storeu_ps(&C[j], c0);
                }
                for (; j < je; ++j) {
                    C[j] += A[k + 0] * b0[j] + A[k + 1] * b1[j] + A[k + 2] * b2[j] + A[k + 3] * b3[j];
                }
            }
            for (; k < K; ++k) {
                const __m256 a0 = _mm256_broadcast_ss(&A[k]);
                const float* b0 = &B[k * N];
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    __m256 c0 = _mm256_loadu_ps(&C[j]);
                    c0 = _mm256_fmadd_ps(a0, _mm256_loadu_ps(b0 + j), c0);
                    _mm256_storeu_ps(&C[j], c0);
                }
                for (; j < je; ++j) C[j] += A[k] * b0[j];
            }
        }
        return;
    }

    if (M == 2) {
        const float* A0 = A;
        const float* A1 = A + K;
        float* C0 = C;
        float* C1 = C + N;
        size_t j = j_begin;
        for (; j + 31 < j_end; j += 32) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                   c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                   c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 b3 = _mm256_loadu_ps(bp + 24);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01);
                c02 = _mm256_fmadd_ps(a0, b2, c02); c03 = _mm256_fmadd_ps(a0, b3, c03);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11);
                c12 = _mm256_fmadd_ps(a1, b2, c12); c13 = _mm256_fmadd_ps(a1, b3, c13);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01);
            _mm256_storeu_ps(&C0[j + 16], c02); _mm256_storeu_ps(&C0[j + 24], c03);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11);
            _mm256_storeu_ps(&C1[j + 16], c12); _mm256_storeu_ps(&C1[j + 24], c13);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv;
                s1 += A1[k] * bv;
            }
            C0[j] = s0;
            C1[j] = s1;
        }
        return;
    }

    if (M == 3) {
        const float* A0 = A;
        const float* A1 = A + K;
        const float* A2 = A + 2 * K;
        float* C0 = C;
        float* C1 = C + N;
        float* C2 = C + 2 * N;
        size_t j = j_begin;
        for (; j + 23 < j_end; j += 24) {
            __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
            __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
            __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const float* bp = &B[k * N + j];
                const __m256 b0 = _mm256_loadu_ps(bp + 0);
                const __m256 b1 = _mm256_loadu_ps(bp + 8);
                const __m256 b2 = _mm256_loadu_ps(bp + 16);
                const __m256 a0 = _mm256_broadcast_ss(&A0[k]);
                const __m256 a1 = _mm256_broadcast_ss(&A1[k]);
                const __m256 a2 = _mm256_broadcast_ss(&A2[k]);
                c00 = _mm256_fmadd_ps(a0, b0, c00); c01 = _mm256_fmadd_ps(a0, b1, c01); c02 = _mm256_fmadd_ps(a0, b2, c02);
                c10 = _mm256_fmadd_ps(a1, b0, c10); c11 = _mm256_fmadd_ps(a1, b1, c11); c12 = _mm256_fmadd_ps(a1, b2, c12);
                c20 = _mm256_fmadd_ps(a2, b0, c20); c21 = _mm256_fmadd_ps(a2, b1, c21); c22 = _mm256_fmadd_ps(a2, b2, c22);
            }
            _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
            _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
            _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        }
        for (; j + 7 < j_end; j += 8) {
            __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(), c20 = _mm256_setzero_ps();
            for (size_t k = 0; k < K; ++k) {
                const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
                c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
                c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
                c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            }
            _mm256_storeu_ps(&C0[j], c00);
            _mm256_storeu_ps(&C1[j], c10);
            _mm256_storeu_ps(&C2[j], c20);
        }
        for (; j < j_end; ++j) {
            float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                const float bv = B[k * N + j];
                s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv;
            }
            C0[j] = s0; C1[j] = s1; C2[j] = s2;
        }
        return;
    }

    // M == 4: 4x24 (higher B-reuse dominates bandwidth on Xeon/modern OoO cores)
    const float* A0 = A;
    const float* A1 = A + K;
    const float* A2 = A + 2 * K;
    const float* A3 = A + 3 * K;
    float* C0 = C;
    float* C1 = C + N;
    float* C2 = C + 2 * N;
    float* C3 = C + 3 * N;
    size_t j = j_begin;
    for (; j + 23 < j_end; j += 24) {
        __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(), c02 = _mm256_setzero_ps();
        __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(), c12 = _mm256_setzero_ps();
        __m256 c20 = _mm256_setzero_ps(), c21 = _mm256_setzero_ps(), c22 = _mm256_setzero_ps();
        __m256 c30 = _mm256_setzero_ps(), c31 = _mm256_setzero_ps(), c32 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const float* bp = &B[k * N + j];
            const __m256 b0 = _mm256_loadu_ps(bp + 0);
            const __m256 b1 = _mm256_loadu_ps(bp + 8);
            const __m256 b2 = _mm256_loadu_ps(bp + 16);
            __m256 av = _mm256_broadcast_ss(&A0[k]);
            c00 = _mm256_fmadd_ps(av, b0, c00); c01 = _mm256_fmadd_ps(av, b1, c01); c02 = _mm256_fmadd_ps(av, b2, c02);
            av = _mm256_broadcast_ss(&A1[k]);
            c10 = _mm256_fmadd_ps(av, b0, c10); c11 = _mm256_fmadd_ps(av, b1, c11); c12 = _mm256_fmadd_ps(av, b2, c12);
            av = _mm256_broadcast_ss(&A2[k]);
            c20 = _mm256_fmadd_ps(av, b0, c20); c21 = _mm256_fmadd_ps(av, b1, c21); c22 = _mm256_fmadd_ps(av, b2, c22);
            av = _mm256_broadcast_ss(&A3[k]);
            c30 = _mm256_fmadd_ps(av, b0, c30); c31 = _mm256_fmadd_ps(av, b1, c31); c32 = _mm256_fmadd_ps(av, b2, c32);
        }
        _mm256_storeu_ps(&C0[j + 0], c00); _mm256_storeu_ps(&C0[j + 8], c01); _mm256_storeu_ps(&C0[j + 16], c02);
        _mm256_storeu_ps(&C1[j + 0], c10); _mm256_storeu_ps(&C1[j + 8], c11); _mm256_storeu_ps(&C1[j + 16], c12);
        _mm256_storeu_ps(&C2[j + 0], c20); _mm256_storeu_ps(&C2[j + 8], c21); _mm256_storeu_ps(&C2[j + 16], c22);
        _mm256_storeu_ps(&C3[j + 0], c30); _mm256_storeu_ps(&C3[j + 8], c31); _mm256_storeu_ps(&C3[j + 16], c32);
    }
    for (; j + 7 < j_end; j += 8) {
        __m256 c00 = _mm256_setzero_ps(), c10 = _mm256_setzero_ps(),
               c20 = _mm256_setzero_ps(), c30 = _mm256_setzero_ps();
        for (size_t k = 0; k < K; ++k) {
            const __m256 b0 = _mm256_loadu_ps(&B[k * N + j]);
            c00 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A0[k]), b0, c00);
            c10 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A1[k]), b0, c10);
            c20 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A2[k]), b0, c20);
            c30 = _mm256_fmadd_ps(_mm256_broadcast_ss(&A3[k]), b0, c30);
        }
        _mm256_storeu_ps(&C0[j], c00); _mm256_storeu_ps(&C1[j], c10);
        _mm256_storeu_ps(&C2[j], c20); _mm256_storeu_ps(&C3[j], c30);
    }
    for (; j < j_end; ++j) {
        float s0 = 0.0f, s1 = 0.0f, s2 = 0.0f, s3 = 0.0f;
        for (size_t k = 0; k < K; ++k) {
            const float bv = B[k * N + j];
            s0 += A0[k] * bv; s1 += A1[k] * bv; s2 += A2[k] * bv; s3 += A3[k] * bv;
        }
        C0[j] = s0; C1[j] = s1; C2[j] = s2; C3[j] = s3;
    }
}

// ============================================================================
// BLIS f32 Single-Thread & OpenMP Drivers
// ============================================================================
static XK_TARGET_AVX2_FMA void dispatch_micro_6x16_f32(
    size_t kc, bool init_c,
    const float* XK_RESTRICT A_packed,
    const float* XK_RESTRICT B_packed,
    float* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr, bool use_asm_kernel) {
    if (mr == 6 && nr == 16) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x16_full_asm_f32(kc, init_c, A_packed, B_packed, C, ldc);
            return;
        }
#else
        (void)use_asm_kernel;
#endif
        micro_6x16_full_f32(kc, init_c, A_packed, B_packed, C, ldc);
    } else {
        micro_6x16_edge_f32(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws, bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f32(b_need, a_need, 1);
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    float* b_packed_ptr = ws.b_packed();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                   b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32(
                            kc, init_c,
                            a_packed_ptr + ir * kc,
                            b_slab,
                            &C[(ic + ir) * N + (jc + jr)], N,
                            mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f32_omp_impl(
    const float* A, const float* B, float* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;

    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    float* b_packed_ptr = ws.b_packed();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);

                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 16;
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                               b_packed_ptr + jr * kc_cap);
                        }

                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                const float* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x16_f32(
                                        kc, init_c,
                                        a_packed_ptr + ir * kc,
                                        b_slab,
                                        &C[(ic + ir) * N + (jc + jr)], N,
                                        mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    // M-axis parallelism: collaborative B packing + disjoint M-panel compute
    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }

        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        float* a_packed_ptr = ws.a_packed_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                float* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 16;
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    pack_b_slab_16_f32(kc, nr, &B[pc * N + (jc + jr)], N,
                                       b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f32(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }

                    for (size_t jr = 0; jr < nc; jr += 16) {
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        const float* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x16_f32(
                                kc, init_c,
                                a_packed_ptr + ir * kc,
                                b_slab,
                                &C[(ic + ir) * N + (jc + jr)], N,
                                mr, nr, use_asm_kernel);
                        }
                    }
                }

                // Double-buffered B_packed cuts barriers in half (only implicit omp-for barrier needed).
                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif

// ============================================================================
// Upgraded f64 BLIS 6x8 Kernels (4x K-unrolled, dual-broadcast, workspace + OMP)
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A, size_t lda,
    double* XK_RESTRICT A_packed) {
    if (mr == 6) {
        const double* a0 = A;
        const double* a1 = A + lda;
        const double* a2 = A + 2 * lda;
        const double* a3 = A + 3 * lda;
        const double* a4 = A + 4 * lda;
        const double* a5 = A + 5 * lda;
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            const __m128d r0 = _mm_loadu_pd(a0 + k);
            const __m128d r1 = _mm_loadu_pd(a1 + k);
            const __m128d r2 = _mm_loadu_pd(a2 + k);
            const __m128d r3 = _mm_loadu_pd(a3 + k);
            const __m128d r4 = _mm_loadu_pd(a4 + k);
            const __m128d r5 = _mm_loadu_pd(a5 + k);
            _mm_storeu_pd(A_packed + 0, _mm_unpacklo_pd(r0, r1));
            _mm_storeu_pd(A_packed + 2, _mm_unpacklo_pd(r2, r3));
            _mm_storeu_pd(A_packed + 4, _mm_unpacklo_pd(r4, r5));
            _mm_storeu_pd(A_packed + 6, _mm_unpackhi_pd(r0, r1));
            _mm_storeu_pd(A_packed + 8, _mm_unpackhi_pd(r2, r3));
            _mm_storeu_pd(A_packed + 10, _mm_unpackhi_pd(r4, r5));
            A_packed += 12;
        }
        for (; k < kc; ++k) {
            A_packed[0] = a0[k]; A_packed[1] = a1[k];
            A_packed[2] = a2[k]; A_packed[3] = a3[k];
            A_packed[4] = a4[k]; A_packed[5] = a5[k];
            A_packed += 6;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) A_packed[r] = A[r * lda + k];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B, size_t ldb,
    double* XK_RESTRICT B_packed) {
    if (nr == 8) {
        for (size_t k = 0; k < kc; ++k) {
            const double* bp = &B[k * ldb];
            _mm256_store_pd(B_packed + 0, _mm256_loadu_pd(bp));
            _mm256_store_pd(B_packed + 4, _mm256_loadu_pd(bp + 4));
            B_packed += 8;
        }
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * ldb + c];
            for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
            B_packed += 8;
        }
    }
}

#define XK_FMA_STEP_6x8_F64(ap, bp)                       \
    do {                                                  \
        const __m256d b0 = _mm256_load_pd((bp) + 0);      \
        const __m256d b1 = _mm256_load_pd((bp) + 4);      \
        __m256d a0 = _mm256_broadcast_sd((ap) + 0);       \
        c00 = _mm256_fmadd_pd(a0, b0, c00);               \
        c01 = _mm256_fmadd_pd(a0, b1, c01);               \
        a0 = _mm256_broadcast_sd((ap) + 1);               \
        c10 = _mm256_fmadd_pd(a0, b0, c10);               \
        c11 = _mm256_fmadd_pd(a0, b1, c11);               \
        a0 = _mm256_broadcast_sd((ap) + 2);               \
        c20 = _mm256_fmadd_pd(a0, b0, c20);               \
        c21 = _mm256_fmadd_pd(a0, b1, c21);               \
        a0 = _mm256_broadcast_sd((ap) + 3);               \
        c30 = _mm256_fmadd_pd(a0, b0, c30);               \
        c31 = _mm256_fmadd_pd(a0, b1, c31);               \
        a0 = _mm256_broadcast_sd((ap) + 4);               \
        c40 = _mm256_fmadd_pd(a0, b0, c40);               \
        c41 = _mm256_fmadd_pd(a0, b1, c41);               \
        a0 = _mm256_broadcast_sd((ap) + 5);               \
        c50 = _mm256_fmadd_pd(a0, b0, c50);               \
        c51 = _mm256_fmadd_pd(a0, b1, c51);               \
    } while (0)

static XK_TARGET_AVX2_FMA void micro_6x8_full_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        c00 = _mm256_loadu_pd(&C[0 * ldc]); c01 = _mm256_loadu_pd(&C[0 * ldc + 4]);
        c10 = _mm256_loadu_pd(&C[1 * ldc]); c11 = _mm256_loadu_pd(&C[1 * ldc + 4]);
        c20 = _mm256_loadu_pd(&C[2 * ldc]); c21 = _mm256_loadu_pd(&C[2 * ldc + 4]);
        c30 = _mm256_loadu_pd(&C[3 * ldc]); c31 = _mm256_loadu_pd(&C[3 * ldc + 4]);
        c40 = _mm256_loadu_pd(&C[4 * ldc]); c41 = _mm256_loadu_pd(&C[4 * ldc + 4]);
        c50 = _mm256_loadu_pd(&C[5 * ldc]); c51 = _mm256_loadu_pd(&C[5 * ldc + 4]);
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    _mm256_storeu_pd(&C[0 * ldc], c00); _mm256_storeu_pd(&C[0 * ldc + 4], c01);
    _mm256_storeu_pd(&C[1 * ldc], c10); _mm256_storeu_pd(&C[1 * ldc + 4], c11);
    _mm256_storeu_pd(&C[2 * ldc], c20); _mm256_storeu_pd(&C[2 * ldc + 4], c21);
    _mm256_storeu_pd(&C[3 * ldc], c30); _mm256_storeu_pd(&C[3 * ldc + 4], c31);
    _mm256_storeu_pd(&C[4 * ldc], c40); _mm256_storeu_pd(&C[4 * ldc + 4], c41);
    _mm256_storeu_pd(&C[5 * ldc], c50); _mm256_storeu_pd(&C[5 * ldc + 4], c51);
}

static XK_TARGET_AVX2_FMA void micro_6x8_edge_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr) {
    __m256d c00, c01, c10, c11, c20, c21, c30, c31, c40, c41, c50, c51;

    alignas(32) const int64_t mask_arr[8] = {
        (nr > 0) ? -1LL : 0LL, (nr > 1) ? -1LL : 0LL,
        (nr > 2) ? -1LL : 0LL, (nr > 3) ? -1LL : 0LL,
        (nr > 4) ? -1LL : 0LL, (nr > 5) ? -1LL : 0LL,
        (nr > 6) ? -1LL : 0LL, (nr > 7) ? -1LL : 0LL
    };
    const __m256i m0 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr));
    const __m256i m1 = _mm256_load_si256(reinterpret_cast<const __m256i*>(mask_arr + 4));

    if (init_c) {
        c00 = _mm256_setzero_pd(); c01 = _mm256_setzero_pd();
        c10 = _mm256_setzero_pd(); c11 = _mm256_setzero_pd();
        c20 = _mm256_setzero_pd(); c21 = _mm256_setzero_pd();
        c30 = _mm256_setzero_pd(); c31 = _mm256_setzero_pd();
        c40 = _mm256_setzero_pd(); c41 = _mm256_setzero_pd();
        c50 = _mm256_setzero_pd(); c51 = _mm256_setzero_pd();
    } else {
        const __m256d z = _mm256_setzero_pd();
        c00 = (mr > 0) ? _mm256_maskload_pd(&C[0 * ldc], m0) : z;
        c01 = (mr > 0 && nr > 4) ? _mm256_maskload_pd(&C[0 * ldc + 4], m1) : z;
        c10 = (mr > 1) ? _mm256_maskload_pd(&C[1 * ldc], m0) : z;
        c11 = (mr > 1 && nr > 4) ? _mm256_maskload_pd(&C[1 * ldc + 4], m1) : z;
        c20 = (mr > 2) ? _mm256_maskload_pd(&C[2 * ldc], m0) : z;
        c21 = (mr > 2 && nr > 4) ? _mm256_maskload_pd(&C[2 * ldc + 4], m1) : z;
        c30 = (mr > 3) ? _mm256_maskload_pd(&C[3 * ldc], m0) : z;
        c31 = (mr > 3 && nr > 4) ? _mm256_maskload_pd(&C[3 * ldc + 4], m1) : z;
        c40 = (mr > 4) ? _mm256_maskload_pd(&C[4 * ldc], m0) : z;
        c41 = (mr > 4 && nr > 4) ? _mm256_maskload_pd(&C[4 * ldc + 4], m1) : z;
        c50 = (mr > 5) ? _mm256_maskload_pd(&C[5 * ldc], m0) : z;
        c51 = (mr > 5 && nr > 4) ? _mm256_maskload_pd(&C[5 * ldc + 4], m1) : z;
    }

    size_t k = 0;
    for (; k + 3 < kc; k += 4) {
        XK_FMA_STEP_6x8_F64(A_packed + 0,  B_packed + 0);
        XK_FMA_STEP_6x8_F64(A_packed + 6,  B_packed + 8);
        XK_FMA_STEP_6x8_F64(A_packed + 12, B_packed + 16);
        XK_FMA_STEP_6x8_F64(A_packed + 18, B_packed + 24);
        A_packed += 24;
        B_packed += 32;
    }
    for (; k < kc; ++k) {
        XK_FMA_STEP_6x8_F64(A_packed, B_packed);
        A_packed += 6;
        B_packed += 8;
    }

    if (mr > 0) { _mm256_maskstore_pd(&C[0 * ldc], m0, c00); if (nr > 4) _mm256_maskstore_pd(&C[0 * ldc + 4], m1, c01); }
    if (mr > 1) { _mm256_maskstore_pd(&C[1 * ldc], m0, c10); if (nr > 4) _mm256_maskstore_pd(&C[1 * ldc + 4], m1, c11); }
    if (mr > 2) { _mm256_maskstore_pd(&C[2 * ldc], m0, c20); if (nr > 4) _mm256_maskstore_pd(&C[2 * ldc + 4], m1, c21); }
    if (mr > 3) { _mm256_maskstore_pd(&C[3 * ldc], m0, c30); if (nr > 4) _mm256_maskstore_pd(&C[3 * ldc + 4], m1, c31); }
    if (mr > 4) { _mm256_maskstore_pd(&C[4 * ldc], m0, c40); if (nr > 4) _mm256_maskstore_pd(&C[4 * ldc + 4], m1, c41); }
    if (mr > 5) { _mm256_maskstore_pd(&C[5 * ldc], m0, c50); if (nr > 4) _mm256_maskstore_pd(&C[5 * ldc + 4], m1, c51); }
}

#undef XK_FMA_STEP_6x8_F64

#if XK_ENABLE_X86_64_ASM_KERNEL
static XK_TARGET_AVX2_FMA void micro_6x8_full_asm_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc) {
    const size_t ldc_bytes = ldc * sizeof(double);
    const size_t k_quads = kc >> 2;
    const size_t k_rem = kc & 3;
    const uint64_t init_flag = init_c ? 1ULL : 0ULL;

    if (!init_c) {
        _mm_prefetch(reinterpret_cast<const char*>(C + 0 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 1 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 2 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 3 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 4 * ldc), _MM_HINT_T0);
        _mm_prefetch(reinterpret_cast<const char*>(C + 5 * ldc), _MM_HINT_T0);
    }
    const double* a_ptr = A_packed;
    const double* b_ptr = B_packed;
    double* c_ptr = C;
    size_t cnt = k_quads;
    size_t rem = k_rem;

    __asm__ __volatile__(
        "testq %[init_f], %[init_f]\n\t"
        "jz 1f\n\t"
        "vxorpd %%ymm4,  %%ymm4,  %%ymm4\n\t"
        "vxorpd %%ymm5,  %%ymm5,  %%ymm5\n\t"
        "vxorpd %%ymm6,  %%ymm6,  %%ymm6\n\t"
        "vxorpd %%ymm7,  %%ymm7,  %%ymm7\n\t"
        "vxorpd %%ymm8,  %%ymm8,  %%ymm8\n\t"
        "vxorpd %%ymm9,  %%ymm9,  %%ymm9\n\t"
        "vxorpd %%ymm10, %%ymm10, %%ymm10\n\t"
        "vxorpd %%ymm11, %%ymm11, %%ymm11\n\t"
        "vxorpd %%ymm12, %%ymm12, %%ymm12\n\t"
        "vxorpd %%ymm13, %%ymm13, %%ymm13\n\t"
        "vxorpd %%ymm14, %%ymm14, %%ymm14\n\t"
        "vxorpd %%ymm15, %%ymm15, %%ymm15\n\t"
        "jmp 2f\n\t"
        "1:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm4\n\t"
        "vmovupd 32(%%rax), %%ymm5\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm6\n\t"
        "vmovupd 32(%%rax), %%ymm7\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm8\n\t"
        "vmovupd 32(%%rax), %%ymm9\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm10\n\t"
        "vmovupd 32(%%rax), %%ymm11\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm12\n\t"
        "vmovupd 32(%%rax), %%ymm13\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd   (%%rax), %%ymm14\n\t"
        "vmovupd 32(%%rax), %%ymm15\n\t"

        "2:\n\t"
        "testq %[cnt], %[cnt]\n\t"
        "jz 4f\n\t"
        ".p2align 4\n\t"
        "3:\n\t"
        "prefetcht0 384(%[a])\n\t"
        "prefetcht0 512(%[b])\n\t"
        "prefetcht0 576(%[b])\n\t"

        // k + 0
        "vmovapd    0(%[b]), %%ymm0\n\t"
        "vmovapd   32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 1
        "vmovapd   64(%[b]), %%ymm0\n\t"
        "vmovapd   96(%[b]), %%ymm1\n\t"
        "vbroadcastsd 48(%[a]), %%ymm2\n\t"
        "vbroadcastsd 56(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 64(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 72(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 80(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 88(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 2
        "vmovapd  128(%[b]), %%ymm0\n\t"
        "vmovapd  160(%[b]), %%ymm1\n\t"
        "vbroadcastsd 96(%[a]), %%ymm2\n\t"
        "vbroadcastsd 104(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 112(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 120(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 128(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 136(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        // k + 3
        "vmovapd  192(%[b]), %%ymm0\n\t"
        "vmovapd  224(%[b]), %%ymm1\n\t"
        "vbroadcastsd 144(%[a]), %%ymm2\n\t"
        "vbroadcastsd 152(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 160(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 168(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 176(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 184(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"

        "addq $192, %[a]\n\t"
        "addq $256, %[b]\n\t"
        "decq %[cnt]\n\t"
        "jnz 3b\n\t"

        "4:\n\t"
        "testq %[rem], %[rem]\n\t"
        "jz 6f\n\t"
        "5:\n\t"
        "vmovapd   0(%[b]), %%ymm0\n\t"
        "vmovapd  32(%[b]), %%ymm1\n\t"
        "vbroadcastsd  0(%[a]), %%ymm2\n\t"
        "vbroadcastsd  8(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm4\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm5\n\t"
        "vbroadcastsd 16(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm6\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm7\n\t"
        "vbroadcastsd 24(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm8\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm9\n\t"
        "vbroadcastsd 32(%[a]), %%ymm2\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm10\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm11\n\t"
        "vbroadcastsd 40(%[a]), %%ymm3\n\t"
        "vfmadd231pd %%ymm0, %%ymm2, %%ymm12\n\t"
        "vfmadd231pd %%ymm1, %%ymm2, %%ymm13\n\t"
        "vfmadd231pd %%ymm0, %%ymm3, %%ymm14\n\t"
        "vfmadd231pd %%ymm1, %%ymm3, %%ymm15\n\t"
        "addq $48, %[a]\n\t"
        "addq $64, %[b]\n\t"
        "decq %[rem]\n\t"
        "jnz 5b\n\t"

        "6:\n\t"
        "movq %[c], %%rax\n\t"
        "vmovupd %%ymm4,    (%%rax)\n\t"
        "vmovupd %%ymm5,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm6,    (%%rax)\n\t"
        "vmovupd %%ymm7,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm8,    (%%rax)\n\t"
        "vmovupd %%ymm9,  32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm10,   (%%rax)\n\t"
        "vmovupd %%ymm11, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm12,   (%%rax)\n\t"
        "vmovupd %%ymm13, 32(%%rax)\n\t"
        "addq %[ldcb], %%rax\n\t"
        "vmovupd %%ymm14,   (%%rax)\n\t"
        "vmovupd %%ymm15, 32(%%rax)\n\t"
        : [a] "+r"(a_ptr), [b] "+r"(b_ptr), [cnt] "+r"(cnt), [rem] "+r"(rem)
        : [c] "r"(c_ptr), [ldcb] "r"(ldc_bytes), [init_f] "r"(init_flag)
        : "rax", "cc", "memory",
          "ymm0", "ymm1", "ymm2", "ymm3",
          "ymm4", "ymm5", "ymm6", "ymm7",
          "ymm8", "ymm9", "ymm10", "ymm11",
          "ymm12", "ymm13", "ymm14", "ymm15");
}
#endif

static inline XK_TARGET_AVX2_FMA void dispatch_micro_6x8_f64(
    size_t kc, bool init_c,
    const double* XK_RESTRICT A_packed,
    const double* XK_RESTRICT B_packed,
    double* XK_RESTRICT C, size_t ldc,
    size_t mr, size_t nr,
    bool use_asm_kernel) {
    if (mr == 6 && nr == 8) {
#if XK_ENABLE_X86_64_ASM_KERNEL
        if (use_asm_kernel) {
            micro_6x8_full_asm_f64(kc, init_c, A_packed, B_packed, C, ldc);
        } else {
            micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
        }
#else
        (void)use_asm_kernel;
        micro_6x8_full_f64(kc, init_c, A_packed, B_packed, C, ldc);
#endif
    } else {
        (void)use_asm_kernel;
        micro_6x8_edge_f64(kc, init_c, A_packed, B_packed, C, ldc, mr, nr);
    }
}


static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    XK_Workspace& ws,
    bool use_asm_kernel) {
    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);

    ws.prepare_f64(b_need, a_need, 1);
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    double* b_packed_ptr = ws.b_packed_f64();

    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0);

            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                  b_packed_ptr + jr * kc);
            }

            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                       a_packed_ptr + ir * kc);
                }

                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                               b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                               mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#if defined(_OPENMP)
static XK_TARGET_AVX2_FMA void gemm_avx2_blis_f64_omp_impl(
    const double* A, const double* B, double* C,
    size_t M, size_t K, size_t N,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);

    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) &&
                num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN
                   : XK_ParallelAxis::AxisM;
    }

    const size_t max_work_units =
        (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_work_units <= 1 || thread_count == 1) {
        if (actual_thread_count != 0) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
    if (static_cast<size_t>(thread_count) > max_work_units) {
        thread_count = static_cast<int>(max_work_units);
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need_per_thread = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need_per_thread,
                                  thread_count, ws.memory_budget_bytes());

    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need_per_thread, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

    if (axis == XK_ParallelAxis::AxisN) {
        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != 0) *actual_thread_count = nth;
            }
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                const size_t j_start =
                    (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t j_end =
                    (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                if (j_start < j_end) {
                    for (size_t pc = 0; pc < K; pc += KC) {
                        const size_t kc = std::min(KC, K - pc);
                        const bool init_c = (pc == 0);
                        for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                            const size_t jr = jr_idx * 8;
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                              b_packed_ptr + jr * kc_cap);
                        }
                        for (size_t ic = 0; ic < M; ic += MC) {
                            const size_t mc = std::min(MC, M - ic);
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                                   a_packed_ptr + ir * kc);
                            }
                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                const double* b_slab = b_packed_ptr + jr * kc_cap;
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                           b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                           mr, nr, use_asm_kernel);
                                }
                            }
                        }
                    }
                }
                if (jc + NC < N) {
                    #pragma omp barrier
                }
            }
        }
        return;
    }

    #pragma omp parallel num_threads(thread_count)
    {
        const int tid = omp_get_thread_num();
        const int nth = omp_get_num_threads();
        #pragma omp single nowait
        {
            if (actual_thread_count != 0) *actual_thread_count = nth;
        }
        const size_t p_start =
            (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
        const size_t p_end =
            (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
        const size_t m_start = p_start * 6;
        const size_t m_end = std::min(M, p_end * 6);
        double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

        size_t tile_idx = 0;
        for (size_t jc = 0; jc < N; jc += NC) {
            const size_t nc = std::min(NC, N - jc);
            const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);

            for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                const size_t kc = std::min(KC, K - pc);
                const bool init_c = (pc == 0);
                double* const b_cur = use_double_buf
                    ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                    : b_packed_ptr;

                const std::ptrdiff_t num_jr_s = static_cast<std::ptrdiff_t>(num_jr);
                #pragma omp for schedule(static)
                for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < num_jr_s; ++jr_idx_s) {
                    const size_t jr_idx = static_cast<size_t>(jr_idx_s);
                    const size_t jr = jr_idx * 8;
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    pack_b_slab_8_f64(kc, nr, &B[pc * N + (jc + jr)], N,
                                      b_cur + jr * kc);
                }

                for (size_t ic = m_start; ic < m_end; ic += MC) {
                    const size_t mc = std::min(MC, m_end - ic);
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        pack_a_panel_6_f64(mr, kc, &A[(ic + ir) * K + pc], K,
                                           a_packed_ptr + ir * kc);
                    }
                    for (size_t jr = 0; jr < nc; jr += 8) {
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        const double* b_slab = b_cur + jr * kc;
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                   b_slab, &C[(ic + ir) * N + (jc + jr)], N,
                                                   mr, nr, use_asm_kernel);
                        }
                    }
                }

                if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                    #pragma omp barrier
                }
            }
        }
    }
}
#endif


// ============================================================================
// Zero-Pack Thin-N Streaming AVX2+FMA Kernel (N in 1..4)
// L1d-resident K-tiled Bt[4][1024] on stack (0 KiB workspace), parallel on M.
// ============================================================================
static inline XK_TARGET_AVX2_FMA float hsum256_ps(__m256 v) {
    const __m128 lo = _mm256_castps256_ps128(v);
    const __m128 hi = _mm256_extractf128_ps(v, 1);
    __m128 s = _mm_add_ps(lo, hi);
    s = _mm_add_ps(s, _mm_movehl_ps(s, s));
    s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1));
    return _mm_cvtss_f32(s);
}

static XK_TARGET_AVX2_FMA void thin_n_block_f32(
    const float* XK_RESTRICT A, const float* XK_RESTRICT B, float* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t i_begin, size_t i_end) {
    constexpr size_t KC_TN = 1024;
    alignas(32) float Bt[4][KC_TN];

    for (size_t pc = 0; pc < K; pc += KC_TN) {
        const size_t kc = std::min(KC_TN, K - pc);
        const bool first_k = (pc == 0);
        // Transpose tiny K_block x N (<= 16 KiB) into L1-resident contiguous columns
        for (size_t k = 0; k < kc; ++k) {
            const float* bp = B + (pc + k) * N;
            for (size_t n = 0; n < N; ++n) Bt[n][k] = bp[n];
        }

        if (N == 4) {
            size_t i = i_begin;
            for (; i + 1 < i_end; i += 2) {
                const float* a0 = A + i * K + pc;
                const float* a1 = A + (i + 1) * K + pc;
                __m256 c00 = _mm256_setzero_ps(), c01 = _mm256_setzero_ps(),
                       c02 = _mm256_setzero_ps(), c03 = _mm256_setzero_ps();
                __m256 c10 = _mm256_setzero_ps(), c11 = _mm256_setzero_ps(),
                       c12 = _mm256_setzero_ps(), c13 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 b0 = _mm256_load_ps(&Bt[0][k]);
                    const __m256 b1 = _mm256_load_ps(&Bt[1][k]);
                    const __m256 b2 = _mm256_load_ps(&Bt[2][k]);
                    const __m256 b3 = _mm256_load_ps(&Bt[3][k]);
                    const __m256 va0 = _mm256_loadu_ps(a0 + k);
                    const __m256 va1 = _mm256_loadu_ps(a1 + k);
                    c00 = _mm256_fmadd_ps(va0, b0, c00);
                    c01 = _mm256_fmadd_ps(va0, b1, c01);
                    c02 = _mm256_fmadd_ps(va0, b2, c02);
                    c03 = _mm256_fmadd_ps(va0, b3, c03);
                    c10 = _mm256_fmadd_ps(va1, b0, c10);
                    c11 = _mm256_fmadd_ps(va1, b1, c11);
                    c12 = _mm256_fmadd_ps(va1, b2, c12);
                    c13 = _mm256_fmadd_ps(va1, b3, c13);
                }
                float s00 = hsum256_ps(c00), s01 = hsum256_ps(c01),
                      s02 = hsum256_ps(c02), s03 = hsum256_ps(c03);
                float s10 = hsum256_ps(c10), s11 = hsum256_ps(c11),
                      s12 = hsum256_ps(c12), s13 = hsum256_ps(c13);
                for (; k < kc; ++k) {
                    const float av0 = a0[k], av1 = a1[k];
                    s00 += av0 * Bt[0][k]; s01 += av0 * Bt[1][k];
                    s02 += av0 * Bt[2][k]; s03 += av0 * Bt[3][k];
                    s10 += av1 * Bt[0][k]; s11 += av1 * Bt[1][k];
                    s12 += av1 * Bt[2][k]; s13 += av1 * Bt[3][k];
                }
                float* cp0 = C + i * 4;
                float* cp1 = C + (i + 1) * 4;
                if (first_k) {
                    cp0[0] = s00; cp0[1] = s01; cp0[2] = s02; cp0[3] = s03;
                    cp1[0] = s10; cp1[1] = s11; cp1[2] = s12; cp1[3] = s13;
                } else {
                    cp0[0] += s00; cp0[1] += s01; cp0[2] += s02; cp0[3] += s03;
                    cp1[0] += s10; cp1[1] += s11; cp1[2] += s12; cp1[3] += s13;
                }
            }
            for (; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                __m256 c0 = _mm256_setzero_ps(), c1 = _mm256_setzero_ps(),
                       c2 = _mm256_setzero_ps(), c3 = _mm256_setzero_ps();
                size_t k = 0;
                for (; k + 7 < kc; k += 8) {
                    const __m256 va = _mm256_loadu_ps(a0 + k);
                    c0 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[0][k]), c0);
                    c1 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[1][k]), c1);
                    c2 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[2][k]), c2);
                    c3 = _mm256_fmadd_ps(va, _mm256_load_ps(&Bt[3][k]), c3);
                }
                float s0 = hsum256_ps(c0), s1 = hsum256_ps(c1),
                      s2 = hsum256_ps(c2), s3 = hsum256_ps(c3);
                for (; k < kc; ++k) {
                    const float av = a0[k];
                    s0 += av * Bt[0][k]; s1 += av * Bt[1][k];
                    s2 += av * Bt[2][k]; s3 += av * Bt[3][k];
                }
                float* cp = C + i * 4;
                if (first_k) { cp[0] = s0; cp[1] = s1; cp[2] = s2; cp[3] = s3; }
                else { cp[0] += s0; cp[1] += s1; cp[2] += s2; cp[3] += s3; }
            }
        } else {
            for (size_t i = i_begin; i < i_end; ++i) {
                const float* a0 = A + i * K + pc;
                for (size_t n = 0; n < N; ++n) {
                    __m256 acc0 = _mm256_setzero_ps();
                    __m256 acc1 = _mm256_setzero_ps();
                    size_t k = 0;
                    for (; k + 15 < kc; k += 16) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                        acc1 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k + 8), _mm256_load_ps(&Bt[n][k + 8]), acc1);
                    }
                    acc0 = _mm256_add_ps(acc0, acc1);
                    for (; k + 7 < kc; k += 8) {
                        acc0 = _mm256_fmadd_ps(_mm256_loadu_ps(a0 + k), _mm256_load_ps(&Bt[n][k]), acc0);
                    }
                    float sum = hsum256_ps(acc0);
                    for (; k < kc; ++k) sum += a0[k] * Bt[n][k];
                    if (first_k) C[i * N + n] = sum;
                    else C[i * N + n] += sum;
                }
            }
        }
    }
    (void)M;
}

// ============================================================================
// Zero-Staging Stride-Aware BLAS Packing & Drivers (f32 and f64)
// Eliminates full-matrix staging copies for TransA/TransB/strided/alpha/beta.
// ============================================================================
static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f32(
    size_t mr, size_t kc, const float* XK_RESTRICT A,
    size_t rsa, size_t csa, float alpha, float* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0f) {
        pack_a_panel_6_f32(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0f);
    if (rsa == 1) {
        // TransA case: rows along mr are contiguous! Sequential loads along mr.
        for (size_t k = 0; k < kc; ++k) {
            const float* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        // NoTrans with alpha != 1: pack then scale in registers
        pack_a_panel_6_f32(6, kc, A, rsa, A_packed);
        const __m256 va = _mm256_set1_ps(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 7 < total; i += 8) {
            _mm256_storeu_ps(A_packed + i, _mm256_mul_ps(_mm256_loadu_ps(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const float v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0f;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_16_strided_f32(
    size_t kc, size_t nr, const float* XK_RESTRICT B,
    size_t rsb, size_t csb, float* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_16_f32(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 16) {
        // TransB case: B[k][c] = B_orig[c * csb + k]; transpose 4x4 blocks via SSE
        size_t k = 0;
        for (; k + 3 < kc; k += 4) {
            for (size_t c0 = 0; c0 < 16; c0 += 4) {
                __m128 r0 = _mm_loadu_ps(&B[(c0 + 0) * csb + k]);
                __m128 r1 = _mm_loadu_ps(&B[(c0 + 1) * csb + k]);
                __m128 r2 = _mm_loadu_ps(&B[(c0 + 2) * csb + k]);
                __m128 r3 = _mm_loadu_ps(&B[(c0 + 3) * csb + k]);
                _MM_TRANSPOSE4_PS(r0, r1, r2, r3);
                _mm_storeu_ps(B_packed + 0 * 16 + c0, r0);
                _mm_storeu_ps(B_packed + 1 * 16 + c0, r1);
                _mm_storeu_ps(B_packed + 2 * 16 + c0, r2);
                _mm_storeu_ps(B_packed + 3 * 16 + c0, r3);
            }
            B_packed += 64;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 16; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 16;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 16; ++c) B_packed[c] = 0.0f;
        B_packed += 16;
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f32_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    float alpha, const float* A, size_t lda,
    const float* B, size_t ldb,
    float beta, float* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 16) + ((N % 16) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    // Pre-scale C by beta once when beta != 0 and beta != 1 (NaN-safe when beta == 0)
    if (beta != 0.0f && beta != 1.0f) {
        const __m256 vb = _mm256_set1_ps(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            float* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            float* row = C + i * ldc;
            size_t j = 0;
            for (; j + 7 < N; j += 8) _mm256_storeu_ps(row + j, _mm256_mul_ps(_mm256_loadu_ps(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 16);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 16);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(float), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f32(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    float* b_packed_ptr = ws.b_packed();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                float* a_packed_ptr = ws.a_packed_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0f);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 16;
                                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                           rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 16;
                                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                                    const float* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                                b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                                mr, nr, use_asm_kernel);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            float* a_packed_ptr = ws.a_packed_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 16) + ((nc % 16) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0f);
                    float* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 16;
                        const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                        pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                   rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 16) {
                            const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                            const float* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                        b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                        mr, nr, use_asm_kernel);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    float* a_packed_ptr = ws.a_packed_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0f);
            for (size_t jr = 0; jr < nc; jr += 16) {
                const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                pack_b_slab_16_strided_f32(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                           rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f32(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 16) {
                    const size_t nr = std::min(static_cast<size_t>(16), nc - jr);
                    const float* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x16_f32(kc, init_c, a_packed_ptr + ir * kc,
                                                b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_a_panel_6_strided_f64(
    size_t mr, size_t kc, const double* XK_RESTRICT A,
    size_t rsa, size_t csa, double alpha, double* XK_RESTRICT A_packed) {
    if (csa == 1 && alpha == 1.0) {
        pack_a_panel_6_f64(mr, kc, A, rsa, A_packed);
        return;
    }
    const bool scale = (alpha != 1.0);
    if (rsa == 1) {
        for (size_t k = 0; k < kc; ++k) {
            const double* col = A + k * csa;
            for (size_t r = 0; r < mr; ++r) A_packed[r] = scale ? (alpha * col[r]) : col[r];
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    } else if (csa == 1 && mr == 6) {
        pack_a_panel_6_f64(6, kc, A, rsa, A_packed);
        const __m256d va = _mm256_set1_pd(alpha);
        const size_t total = 6 * kc;
        size_t i = 0;
        for (; i + 3 < total; i += 4) {
            _mm256_storeu_pd(A_packed + i, _mm256_mul_pd(_mm256_loadu_pd(A_packed + i), va));
        }
        for (; i < total; ++i) A_packed[i] *= alpha;
    } else {
        for (size_t k = 0; k < kc; ++k) {
            for (size_t r = 0; r < mr; ++r) {
                const double v = A[r * rsa + k * csa];
                A_packed[r] = scale ? (alpha * v) : v;
            }
            for (size_t r = mr; r < 6; ++r) A_packed[r] = 0.0;
            A_packed += 6;
        }
    }
}

static XK_TARGET_AVX2_FMA void pack_b_slab_8_strided_f64(
    size_t kc, size_t nr, const double* XK_RESTRICT B,
    size_t rsb, size_t csb, double* XK_RESTRICT B_packed) {
    if (csb == 1) {
        pack_b_slab_8_f64(kc, nr, B, rsb, B_packed);
        return;
    }
    if (rsb == 1 && nr == 8) {
        size_t k = 0;
        for (; k + 1 < kc; k += 2) {
            for (size_t c = 0; c < 8; c += 2) {
                const __m128d r0 = _mm_loadu_pd(&B[(c + 0) * csb + k]);
                const __m128d r1 = _mm_loadu_pd(&B[(c + 1) * csb + k]);
                _mm_storeu_pd(B_packed + 0 * 8 + c, _mm_unpacklo_pd(r0, r1));
                _mm_storeu_pd(B_packed + 1 * 8 + c, _mm_unpackhi_pd(r0, r1));
            }
            B_packed += 16;
        }
        for (; k < kc; ++k) {
            for (size_t c = 0; c < 8; ++c) B_packed[c] = B[c * csb + k];
            B_packed += 8;
        }
        return;
    }
    for (size_t k = 0; k < kc; ++k) {
        for (size_t c = 0; c < nr; ++c) B_packed[c] = B[k * rsb + c * csb];
        for (size_t c = nr; c < 8; ++c) B_packed[c] = 0.0;
        B_packed += 8;
    }
}

static XK_TARGET_AVX2_FMA void gemm_avx2_blis_blas_f64_impl(
    XK_Transpose trans_a, XK_Transpose trans_b,
    size_t M, size_t N, size_t K,
    double alpha, const double* A, size_t lda,
    const double* B, size_t ldb,
    double beta, double* C, size_t ldc,
    size_t MC, size_t KC, size_t NC,
    int thread_count, XK_ParallelAxis axis,
    XK_Workspace& ws, int* actual_thread_count,
    bool use_asm_kernel) {
    const size_t rsa = (trans_a == XK_Transpose::NoTrans) ? lda : 1;
    const size_t csa = (trans_a == XK_Transpose::NoTrans) ? 1 : lda;
    const size_t rsb = (trans_b == XK_Transpose::NoTrans) ? ldb : 1;
    const size_t csb = (trans_b == XK_Transpose::NoTrans) ? 1 : ldb;

    if (thread_count < 1) thread_count = 1;
    const size_t num_m_panels = (M / 6) + ((M % 6) != 0 ? 1 : 0);
    const size_t num_n_slabs = (N / 8) + ((N % 8) != 0 ? 1 : 0);
    if (axis == XK_ParallelAxis::Auto || axis == XK_ParallelAxis::None) {
        axis = (num_m_panels < static_cast<size_t>(thread_count) && num_n_slabs > num_m_panels)
                   ? XK_ParallelAxis::AxisN : XK_ParallelAxis::AxisM;
    }
    const size_t max_units = (axis == XK_ParallelAxis::AxisN) ? num_n_slabs : num_m_panels;
    if (max_units <= 1) thread_count = 1;
    else if (static_cast<size_t>(thread_count) > max_units) thread_count = static_cast<int>(max_units);

    if (beta != 0.0 && beta != 1.0) {
        const __m256d vb = _mm256_set1_pd(beta);
#if defined(_OPENMP)
        #pragma omp parallel for schedule(static) num_threads(thread_count) if(thread_count > 1 && M >= 32)
        for (std::ptrdiff_t i_s = 0; i_s < static_cast<std::ptrdiff_t>(M); ++i_s) {
            double* row = C + static_cast<size_t>(i_s) * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#else
        for (size_t i = 0; i < M; ++i) {
            double* row = C + i * ldc;
            size_t j = 0;
            for (; j + 3 < N; j += 4) _mm256_storeu_pd(row + j, _mm256_mul_pd(_mm256_loadu_pd(row + j), vb));
            for (; j < N; ++j) row[j] *= beta;
        }
#endif
    }

    const size_t mc_cap = xk_detail::checked_round_up(std::min(M, MC), 6);
    const size_t kc_cap = std::min(K, KC);
    const size_t nc_cap = xk_detail::checked_round_up(std::min(N, NC), 8);
    const size_t a_need = xk_detail::checked_element_count(mc_cap, kc_cap);
    const size_t b_need = xk_detail::checked_element_count(kc_cap, nc_cap);
    const size_t b_slot_elems = xk_detail::checked_round_up(b_need, 8);
    const bool use_double_buf =
        (thread_count > 1) && (axis == XK_ParallelAxis::AxisM) && (K > KC || N > NC) &&
        can_double_buffer_b_panel(sizeof(double), b_slot_elems, a_need,
                                  thread_count, ws.memory_budget_bytes());
    ws.prepare_f64(use_double_buf ? (b_slot_elems * 2) : b_need, a_need, thread_count);
    double* b_packed_ptr = ws.b_packed_f64();

#if defined(_OPENMP)
    if (thread_count > 1) {
        if (axis == XK_ParallelAxis::AxisN) {
            #pragma omp parallel num_threads(thread_count)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

                for (size_t jc = 0; jc < N; jc += NC) {
                    const size_t nc = std::min(NC, N - jc);
                    const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                    const size_t j_start = (num_jr * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                    const size_t j_end = (num_jr * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);

                    if (j_start < j_end) {
                        for (size_t pc = 0; pc < K; pc += KC) {
                            const size_t kc = std::min(KC, K - pc);
                            const bool init_c = (pc == 0 && beta == 0.0);

                            for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                const size_t jr = jr_idx * 8;
                                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                          rsb, csb, b_packed_ptr + jr * kc_cap);
                            }

                            for (size_t ic = 0; ic < M; ic += MC) {
                                const size_t mc = std::min(MC, M - ic);
                                for (size_t ir = 0; ir < mc; ir += 6) {
                                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                                }
                                for (size_t jr_idx = j_start; jr_idx < j_end; ++jr_idx) {
                                    const size_t jr = jr_idx * 8;
                                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                                    const double* b_slab = b_packed_ptr + jr * kc_cap;
                                    for (size_t ir = 0; ir < mc; ir += 6) {
                                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                               b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                               mr, nr, use_asm_kernel);
                                    }
                                }
                            }
                        }
                    }
                    if (jc + NC < N) {
                        #pragma omp barrier
                    }
                }
            }
            return;
        }

        #pragma omp parallel num_threads(thread_count)
        {
            const int tid = omp_get_thread_num();
            const int nth = omp_get_num_threads();
            #pragma omp single nowait
            {
                if (actual_thread_count != nullptr) *actual_thread_count = nth;
            }
            const size_t p_start = (num_m_panels * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
            const size_t p_end = (num_m_panels * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
            const size_t m_start = p_start * 6;
            const size_t m_end = std::min(M, p_end * 6);
            double* a_packed_ptr = ws.a_packed_f64_for_thread(tid);

            size_t tile_idx = 0;
            for (size_t jc = 0; jc < N; jc += NC) {
                const size_t nc = std::min(NC, N - jc);
                const size_t num_jr = (nc / 8) + ((nc % 8) != 0 ? 1 : 0);
                for (size_t pc = 0; pc < K; pc += KC, ++tile_idx) {
                    const size_t kc = std::min(KC, K - pc);
                    const bool init_c = (pc == 0 && beta == 0.0);
                    double* const b_cur = use_double_buf
                        ? (b_packed_ptr + (tile_idx & 1U) * b_slot_elems)
                        : b_packed_ptr;

                    #pragma omp for schedule(static)
                    for (std::ptrdiff_t jr_idx_s = 0; jr_idx_s < static_cast<std::ptrdiff_t>(num_jr); ++jr_idx_s) {
                        const size_t jr = static_cast<size_t>(jr_idx_s) * 8;
                        const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                        pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                                  rsb, csb, b_cur + jr * kc);
                    }

                    for (size_t ic = m_start; ic < m_end; ic += MC) {
                        const size_t mc = std::min(MC, m_end - ic);
                        for (size_t ir = 0; ir < mc; ir += 6) {
                            const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                            pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                                       rsa, csa, alpha, a_packed_ptr + ir * kc);
                        }
                        for (size_t jr = 0; jr < nc; jr += 8) {
                            const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                            const double* b_slab = b_cur + jr * kc;
                            for (size_t ir = 0; ir < mc; ir += 6) {
                                const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                                dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                                       b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                                       mr, nr, use_asm_kernel);
                            }
                        }
                    }
                    if (!use_double_buf && (pc + KC < K || jc + NC < N)) {
                        #pragma omp barrier
                    }
                }
            }
        }
        return;
    }
#endif
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
    double* a_packed_ptr = ws.a_packed_f64_for_thread(0);
    for (size_t jc = 0; jc < N; jc += NC) {
        const size_t nc = std::min(NC, N - jc);
        for (size_t pc = 0; pc < K; pc += KC) {
            const size_t kc = std::min(KC, K - pc);
            const bool init_c = (pc == 0 && beta == 0.0);
            for (size_t jr = 0; jr < nc; jr += 8) {
                const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                pack_b_slab_8_strided_f64(kc, nr, B + pc * rsb + (jc + jr) * csb,
                                          rsb, csb, b_packed_ptr + jr * kc);
            }
            for (size_t ic = 0; ic < M; ic += MC) {
                const size_t mc = std::min(MC, M - ic);
                for (size_t ir = 0; ir < mc; ir += 6) {
                    const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                    pack_a_panel_6_strided_f64(mr, kc, A + (ic + ir) * rsa + pc * csa,
                                               rsa, csa, alpha, a_packed_ptr + ir * kc);
                }
                for (size_t jr = 0; jr < nc; jr += 8) {
                    const size_t nr = std::min(static_cast<size_t>(8), nc - jr);
                    const double* b_slab = b_packed_ptr + jr * kc;
                    for (size_t ir = 0; ir < mc; ir += 6) {
                        const size_t mr = std::min(static_cast<size_t>(6), mc - ir);
                        dispatch_micro_6x8_f64(kc, init_c, a_packed_ptr + ir * kc,
                                               b_slab, &C[(ic + ir) * ldc + (jc + jr)], ldc,
                                               mr, nr, use_asm_kernel);
                    }
                }
            }
        }
    }
}

#endif  // XK_ENABLE_X86_AVX2_DISPATCH

// ============================================================================
// Internal Dispatch Wrappers
// ============================================================================
void vector_add_avx2_f32_dispatch(const float* a, const float* b, float* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f32_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void vector_add_avx2_f64_dispatch(const double* a, const double* b, double* c, size_t n) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (has_avx2_only()) {
        vector_add_avx2_f64_impl(a, b, c, n);
        return;
    }
#endif
    for (size_t i = 0; i < n; ++i) c[i] = a[i] + b[i];
}

void gemm_avx2_blis_f32(const float* A, const float* B, float* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws, bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f32_omp(const float* A, const float* B, float* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f32_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count,
                                    use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f32_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

#if XK_ENABLE_X86_AVX2_DISPATCH
static XK_TARGET_AVX2_FMA void thin_m_strip_f64(
    const double* XK_RESTRICT A, const double* XK_RESTRICT B, double* XK_RESTRICT C,
    size_t M, size_t K, size_t N, size_t j_begin, size_t j_end) {
    // L1d-tiled k-outer (4x unrolled for M=1, 2x for M=2..4) / j-inner sequential row streaming
    constexpr size_t kJTile = 128;
    for (size_t jb = j_begin; jb < j_end; jb += kJTile) {
        const size_t je = std::min(j_end, jb + kJTile);
        for (size_t i = 0; i < M; ++i) {
            double* ci = C + i * N;
            for (size_t j = jb; j < je; ++j) ci[j] = 0.0;
        }
        if (M == 1) {
            size_t k = 0;
            for (; k + 3 < K; k += 4) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k + 0]);
                const __m256d a1 = _mm256_broadcast_sd(&A[k + 1]);
                const __m256d a2 = _mm256_broadcast_sd(&A[k + 2]);
                const __m256d a3 = _mm256_broadcast_sd(&A[k + 3]);
                const double* b0 = &B[(k + 0) * N];
                const double* b1 = &B[(k + 1) * N];
                const double* b2 = &B[(k + 2) * N];
                const double* b3 = &B[(k + 3) * N];
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    __m256d c0 = _mm256_loadu_pd(&C[j + 0]);
                    __m256d c1 = _mm256_loadu_pd(&C[j + 4]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j + 4), c1);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 0), c0);
                    c1 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j + 4), c1);
                    _mm256_storeu_pd(&C[j + 0], c0);
                    _mm256_storeu_pd(&C[j + 4], c1);
                }
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    c0 = _mm256_fmadd_pd(a1, _mm256_loadu_pd(b1 + j), c0);
                    c0 = _mm256_fmadd_pd(a2, _mm256_loadu_pd(b2 + j), c0);
                    c0 = _mm256_fmadd_pd(a3, _mm256_loadu_pd(b3 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) {
                    C[j] += A[k + 0] * b0[j] + A[k + 1] * b1[j] + A[k + 2] * b2[j] + A[k + 3] * b3[j];
                }
            }
            for (; k < K; ++k) {
                const __m256d a0 = _mm256_broadcast_sd(&A[k]);
                const double* b0 = &B[k * N];
                size_t j = jb;
                for (; j + 3 < je; j += 4) {
                    __m256d c0 = _mm256_loadu_pd(&C[j]);
                    c0 = _mm256_fmadd_pd(a0, _mm256_loadu_pd(b0 + j), c0);
                    _mm256_storeu_pd(&C[j], c0);
                }
                for (; j < je; ++j) C[j] += A[k] * b0[j];
            }
        } else {
            for (size_t k = 0; k < K; ++k) {
                const double* b0 = &B[k * N];
                __m256d av[4];
                for (size_t i = 0; i < M; ++i) av[i] = _mm256_broadcast_sd(&A[i * K + k]);
                size_t j = jb;
                for (; j + 7 < je; j += 8) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j + 0);
                    const __m256d bv1 = _mm256_loadu_pd(b0 + j + 4);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci + 0, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci + 0)));
                        _mm256_storeu_pd(ci + 4, _mm256_fmadd_pd(av[i], bv1, _mm256_loadu_pd(ci + 4)));
                    }
                }
                for (; j + 3 < je; j += 4) {
                    const __m256d bv0 = _mm256_loadu_pd(b0 + j);
                    for (size_t i = 0; i < M; ++i) {
                        double* ci = C + i * N + j;
                        _mm256_storeu_pd(ci, _mm256_fmadd_pd(av[i], bv0, _mm256_loadu_pd(ci)));
                    }
                }
                for (; j < je; ++j) {
                    const double bv = b0[j];
                    for (size_t i = 0; i < M; ++i) C[i * N + j] += A[i * K + k] * bv;
                }
            }
        }
    }
}
#endif

void gemm_avx2_thin_m_f64(const double* A, const double* B, double* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        constexpr size_t strip_unit = 16;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end   = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end   = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f64(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f64(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_thin_m_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && M >= 1 && M <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = (M <= 2) ? 32 : 24;
        const size_t num_strips = (N / strip_unit) + ((N % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(
                std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin =
                    (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end =
                    (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t j_begin = s_begin * strip_unit;
                const size_t j_end = std::min(N, s_end * strip_unit);
                if (j_begin < j_end) {
                    thin_m_strip_f32(A, B, C, M, K, N, j_begin, j_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_m_strip_f32(A, B, C, M, K, N, 0, N);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}


void gemm_avx2_thin_n_f32(const float* A, const float* B, float* C,
                          size_t M, size_t K, size_t N,
                          int thread_count, int* actual_thread_count) {
    if (actual_thread_count != nullptr) *actual_thread_count = 1;
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma() && N >= 1 && N <= 4) {
#if defined(_OPENMP)
        const size_t strip_unit = 16;
        const size_t num_strips = (M / strip_unit) + ((M % strip_unit) != 0 ? 1 : 0);
        if (thread_count > 1 && num_strips > 1) {
            const int tc = static_cast<int>(std::min(static_cast<size_t>(thread_count), num_strips));
            #pragma omp parallel num_threads(tc)
            {
                const int tid = omp_get_thread_num();
                const int nth = omp_get_num_threads();
                #pragma omp single nowait
                {
                    if (actual_thread_count != nullptr) *actual_thread_count = nth;
                }
                const size_t s_begin = (num_strips * static_cast<size_t>(tid)) / static_cast<size_t>(nth);
                const size_t s_end = (num_strips * static_cast<size_t>(tid + 1)) / static_cast<size_t>(nth);
                const size_t i_begin = s_begin * strip_unit;
                const size_t i_end = std::min(M, s_end * strip_unit);
                if (i_begin < i_end) {
                    thin_n_block_f32(A, B, C, M, K, N, i_begin, i_end);
                }
            }
            return;
        }
#else
        (void)thread_count;
#endif
        thin_n_block_f32(A, B, C, M, K, N, 0, M);
        return;
    }
#else
    (void)thread_count;
#endif
    scalar_gemm_f32(A, B, C, M, K, N, thread_count, actual_thread_count);
}

void gemm_avx2_blis_blas_f32(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             float alpha, const float* A, size_t lda,
                             const float* B, size_t ldb,
                             float beta, float* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_blas_f32_impl(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb, beta, C, ldc,
                                     MC, KC, NC, thread_count, axis, ws,
                                     actual_thread_count, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f32(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count);
}

void gemm_avx2_blis_blas_f64(XK_Transpose trans_a, XK_Transpose trans_b,
                             size_t M, size_t N, size_t K,
                             double alpha, const double* A, size_t lda,
                             const double* B, size_t ldb,
                             double beta, double* C, size_t ldc,
                             size_t MC, size_t KC, size_t NC,
                             int thread_count, XK_ParallelAxis axis,
                             XK_Workspace& ws, int* actual_thread_count,
                             bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_blas_f64_impl(trans_a, trans_b, M, N, K,
                                     alpha, A, lda, B, ldb, beta, C, ldc,
                                     MC, KC, NC, thread_count, axis, ws,
                                     actual_thread_count, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_blas_f64(trans_a, trans_b, M, N, K, alpha, A, lda, B, ldb, beta, C, ldc,
                         thread_count, actual_thread_count);
}

void gemm_avx2_blis_f64(const double* A, const double* B, double* C,
                        size_t M, size_t K, size_t N,
                        size_t MC, size_t KC, size_t NC,
                        XK_Workspace& ws,
                        bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, 1, nullptr);
}

void gemm_avx2_blis_f64_omp(const double* A, const double* B, double* C,
                            size_t M, size_t K, size_t N,
                            size_t MC, size_t KC, size_t NC,
                            int thread_count, XK_ParallelAxis axis,
                            XK_Workspace& ws, int* actual_thread_count,
                            bool use_asm_kernel) {
#if XK_ENABLE_X86_AVX2_DISPATCH && defined(_OPENMP)
    if (XK_has_avx2_fma()) {
        gemm_avx2_blis_f64_omp_impl(A, B, C, M, K, N, MC, KC, NC,
                                    thread_count, axis, ws, actual_thread_count, use_asm_kernel);
        return;
    }
#elif XK_ENABLE_X86_AVX2_DISPATCH
    (void)axis;
    if (XK_has_avx2_fma()) {
        if (actual_thread_count != nullptr) *actual_thread_count = 1;
        gemm_avx2_blis_f64_impl(A, B, C, M, K, N, MC, KC, NC, ws, use_asm_kernel);
        return;
    }
#else
    (void)MC; (void)KC; (void)NC; (void)axis; (void)ws; (void)use_asm_kernel;
#endif
    scalar_gemm_f64(A, B, C, M, K, N, thread_count, actual_thread_count);
}

}  // namespace xk_internal
````
