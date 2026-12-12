#pragma once
#include <algorithm>
#include <cstddef>
#if defined(__ARM_NEON) && !defined(MAXPOOL_FORCE_SCALAR)
#include <arm_neon.h>
#endif

// Contiguous CHW buffers, 2x2 windows with stride 2 and no padding.
// The historical ceilModel argument is reserved. Output uses floor division.
inline void pooling(float *const &src, const int &inWidth, const int &inHeight,
                    const int &inChannel, float* &dest, const int& /*ceilModel*/) {
    if (inWidth < 2 || inHeight < 2 || inChannel < 1) return;
    const int outHeight = inHeight / 2;
    const int outWidth = inWidth / 2;
    const std::size_t inSize = std::size_t(inHeight) * inWidth;
    const std::size_t outSize = std::size_t(outHeight) * outWidth;
#ifdef _OPENMP
    #pragma omp parallel for num_threads(2)
#endif
    for (int c = 0; c < inChannel; ++c) {
        for (int i = 0; i < outHeight; ++i) {
            const float *r0 = src + c * inSize + std::size_t(2 * i) * inWidth;
            const float *r1 = r0 + inWidth;
            float *destptr = dest + c * outSize + std::size_t(i) * outWidth;
            int remain = outWidth;
#if defined(__ARM_NEON) && !defined(MAXPOOL_FORCE_SCALAR)
            int nn = outWidth / 4;
            remain = outWidth % 4;
#if defined(__aarch64__)
            for (; nn > 0; --nn) {
                // Max down two rows, then across adjacent pairs of columns.
                float32x4_t lo = vmaxq_f32(vld1q_f32(r0), vld1q_f32(r1));
                float32x4_t hi = vmaxq_f32(vld1q_f32(r0 + 4), vld1q_f32(r1 + 4));
                vst1q_f32(destptr, vpmaxq_f32(lo, hi));
                r0 += 8;
                r1 += 8;
                destptr += 4;
            }
#else
            if (nn > 0) {
                asm volatile(
                    "0:                             \n"
                    "pld        [%1, #256]          \n"
                    "pld        [%2, #256]          \n"
                    "vld1.f32   {d0-d3}, [%1]!      \n"
                    "vld1.f32   {d4-d7}, [%2]!      \n"
                    "vmax.f32   q0, q0, q2          \n"
                    "vmax.f32   q1, q1, q3          \n"
                    "vpmax.f32  d4, d0, d1          \n"
                    "vpmax.f32  d5, d2, d3          \n"
                    "subs       %0, #1              \n"
                    "vst1.f32   {d4-d5}, [%3]!      \n"
                    "bne        0b                  \n"
                    : "=r"(nn),    // %0
                    "=r"(r0),    // %1
                    "=r"(r1),    // %2
                    "=r"(destptr) // %3
                    : "0"(nn),
                    "1"(r0),
                    "2"(r1),
                    "3"(destptr)
                    : "cc", "memory", "q0", "q1", "q2", "q3");
            }
#endif
#endif
            for (; remain > 0; --remain) {
                const float mx0 = std::max(r0[0], r0[1]);
                const float mx1 = std::max(r1[0], r1[1]);
                *destptr++ = std::max(mx0, mx1);
                r0 += 2;
                r1 += 2;
            }
        }
    }
}
