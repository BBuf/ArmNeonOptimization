#include <algorithm>
#include <cstdio>
#include <limits>
#include <vector>
#include "maxpool2x2s2.h"

static bool check(int w, int h, int channels) {
    const int ow = w / 2, oh = h / 2;
    std::vector<float> input(w * h * channels);
    for (std::size_t i = 0; i < input.size(); ++i) {
        // All real samples are negative. Poison the unused fringe with positive values.
        const int x = i % w, y = (i / w) % h;
        input[i] = (x >= 2 * ow || y >= 2 * oh) ? 12345.f : -float(1 + (i * 157) % 997);
    }
    const int count = channels * ow * oh;
    const float guard = 99999.f;
    std::vector<float> output(count + 2, guard);
    float *dst = output.data() + 1;
    pooling(input.data(), w, h, channels, dst, 0);
    if (output.front() != guard || output.back() != guard) return false;

    for (int c = 0; c < channels; ++c) {
        for (int y = 0; y < oh; ++y) {
            for (int x = 0; x < ow; ++x) {
                float expected = std::numeric_limits<float>::lowest();
                for (int dy = 0; dy < 2; ++dy)
                    for (int dx = 0; dx < 2; ++dx)
                        expected = std::max(expected, input[(c * h + 2 * y + dy) * w + 2 * x + dx]);
                if (dst[(c * oh + y) * ow + x] != expected) return false;
            }
        }
    }
    return true;
}

int main() {
    int cases = 0;
    for (int channels : {1, 3}) {
        for (int h = 1; h <= 11; ++h) {
            for (int w = 1; w <= 33; ++w) {
                if (!check(w, h, channels)) {
                    std::fprintf(stderr, "Mismatch at C=%d H=%d W=%d\n", channels, h, w);
                    return 1;
                }
                ++cases;
            }
        }
    }
#if defined(__aarch64__) && defined(__ARM_NEON) && !defined(MAXPOOL_FORCE_SCALAR)
    std::printf("AArch64 NEON");
#elif defined(__ARM_NEON) && !defined(MAXPOOL_FORCE_SCALAR)
    std::printf("AArch32 NEON");
#else
    std::printf("Scalar");
#endif
    std::printf(": %d shapes passed\n", cases);
}
