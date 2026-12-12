# ARM NEON image kernels

These historical C++ experiments cover box filters, direct convolution and Winograd convolution. One small input shows why it is worth measuring both convolution paths.

## A 3 × 3 convolution on a 6 × 6 input

The original single-thread run used 512 input channels, 1,024 output channels and stride 1. Each implementation ran ten times. For this input the direct kernel finished **2.27 ms sooner**. At 15 × 15 with the same channel counts, the historical table puts Winograd ahead. [Original measurement table](https://github.com/BBuf/ArmNeonOptimization/blob/9e95892f2c47b234bac80f62e45d2fd9edd85987/README.md)

| Input | [Hand-optimized direct convolution](src/convolution_3x3s1.h) | [Winograd F(6, 3)](src/convolution_3x3s1_winograd.h) |
| --- | ---: | ---: |
| 6 × 6 | 74.03 ms | 76.30 ms |
| 15 × 15 | 582.67 ms | 336.81 ms |

The [6 × 6 Winograd harness](src/unit_test_conv_winograd.cpp) produces a 4 × 4 output. It transforms the filter before starting the timer, then clears the output and calls the convolution inside each timed iteration. The shape and the timing boundary both matter when comparing kernels.

## Trace one 2 × 2 max-pooling row

The [original 3 × 5 × 10 example](src/unit_test_maxpool.cpp) now builds without OpenCV. Use a C++11 compiler from the repository root. On AArch64 these commands exercise NEON, and on an x86 host they exercise the scalar fallback.

```sh
c++ -std=c++11 -O2 -Isrc src/unit_test_maxpool.cpp -o /tmp/maxpool-example
/tmp/maxpool-example
c++ -std=c++11 -O2 -Isrc tests/maxpool.cpp -o /tmp/maxpool-check
/tmp/maxpool-check
```

The [kernel](src/maxpool2x2s2.h) takes contiguous channels, height and width in that order in memory. Each horizontal step consumes two input columns. On AArch64, the first eight columns in each of two rows fit into four 128-bit loads.

| Step | Values from the first two rows, channel 0 |
| --- | --- |
| `vmaxq_f32` down columns 0–3 | 1.1935, 1.2700, −0.4183, −0.2690 |
| `vmaxq_f32` down columns 4–7 | 0.0396, 1.1935, 1.2700, −0.4183 |
| `vpmaxq_f32` across adjacent pairs | 1.2700, −0.2690, 1.1935, 1.2700 |
| Scalar maximum for columns 8–9 | 0.0396 |

The scalar tail completes the fifth output. The input height is odd, so the last row contributes nothing. The output shape is **3 × 2 × 5**. Only complete windows count, and the historical `ceilModel` parameter remains unused. Provide separate input and output buffers.

The [reference check](tests/maxpool.cpp) compares every output for 726 shapes against independently indexed windows. Negative samples expose incorrect zero initialization. Positive values in unmatched rows and columns catch accidental inclusion of the fringe. Widths 7, 8, 9 and 10 illustrate, respectively, a scalar-only row, one full vector, a dropped column and one vector plus a scalar output. Recompile the check with `-DMAXPOOL_FORCE_SCALAR` to isolate the scalar path on ARM. The example's single-call timer is for inspection only.

## Other experiments

- [Box filter variants](src/boxFilterBetter.cpp) cover row and column passes, reuse, NEON and prefetching. The historical box-filter table labels its runs Cortex-A17, while the environment note names a HiSilicon 3519A with Cortex-A53 cores. Treat the platform labels separately when citing those results.
- [Build settings](Makefile) preserve the original toolchain configuration. [Test data](test_data) includes convolution reference values.

This is a legacy performance archive.
