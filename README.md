# ARM NEON image kernels

These historical C++ experiments cover box filters, direct convolution and Winograd convolution. One small input shows why it is worth measuring both convolution paths.

## A 3 × 3 convolution on a 6 × 6 input

The original single-thread run used 512 input channels, 1,024 output channels and stride 1. Each implementation ran ten times. For this input the direct kernel finished **2.27 ms sooner**. At 15 × 15 with the same channel counts, the historical table puts Winograd ahead. [Original measurement table](https://github.com/BBuf/ArmNeonOptimization/blob/9e95892f2c47b234bac80f62e45d2fd9edd85987/README.md)

| Input | [Hand-optimized direct convolution](src/convolution_3x3s1.h) | [Winograd F(6, 3)](src/convolution_3x3s1_winograd.h) |
| --- | ---: | ---: |
| 6 × 6 | 74.03 ms | 76.30 ms |
| 15 × 15 | 582.67 ms | 336.81 ms |

The [6 × 6 Winograd harness](src/unit_test_conv_winograd.cpp) produces a 4 × 4 output. It transforms the filter before starting the timer, then clears the output and calls the convolution inside each timed iteration. The shape and the timing boundary both matter when comparing kernels.

## Other experiments

- [Box filter variants](src/boxFilterBetter.cpp) cover row and column passes, reuse, NEON and prefetching. The historical box-filter table labels its runs Cortex-A17, while the environment note names a HiSilicon 3519A with Cortex-A53 cores. Treat the platform labels separately when citing those results.
- [Build settings](Makefile) preserve the original toolchain configuration. [Test data](test_data) includes convolution reference values.

This is a legacy performance archive.
