// Smoke test for an installed NVXK package: only the public C ABI header is
// used, and the program must build with find_package(NVXK REQUIRED).
#include <nvxk_c.h>
#include <cmath>
#include <cstdio>

int main() {
    const float A[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float B[4] = {5.0f, 6.0f, 7.0f, 8.0f};
    float C[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    int threads = 0;
    const int rc = nvxk_sgemm(A, B, C, 2, 2, 2, &threads);
    if (rc != NVXK_OK) {
        std::printf("nvxk_sgemm failed: %d (%s)\n", rc, nvxk_last_error());
        return 1;
    }
    const float expected[4] = {19.0f, 22.0f, 43.0f, 50.0f};
    for (int i = 0; i < 4; ++i) {
        if (std::fabs(C[i] - expected[i]) > 1e-4f) {
            std::printf("mismatch at %d: got %f expected %f\n", i, C[i], expected[i]);
            return 1;
        }
    }
    std::printf("[PASS] installed NVXK package: nvxk_sgemm OK (threads=%d)\n", threads);
    return 0;
}
