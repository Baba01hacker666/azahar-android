#!/usr/bin/env bash
# Compiles and runs the raw headless C++ benchmark suite on Linux (no Android SDK/device needed).
set -euo pipefail

CXX="${CXX:-g++}"
OUT="/tmp/azahar_bench_perf_profiler"

echo "Compiling with ${CXX} -std=c++20 -O3 -Wall -Wextra -Werror..."
"${CXX}" -std=c++20 -O3 -Wall -Wextra -Werror \
    -Isrc/android/app/src/main/jni \
    src/android/app/src/main/jni/perf_profiler.cpp \
    tools/bench_perf_profiler.cpp \
    -o "${OUT}"

"${OUT}"
rm -f "${OUT}"
