# Android Benchmarking & Profiling Guide

Azahar Android supports **two** ways to measure performance:
1. **Raw headless C++ benchmark (no Android device or SDK needed)** — runs anywhere on Linux with `g++`.
2. **On-device `adb` benchmark** — captures real gameplay FPS, 1%/0.1% lows, frametimes, RAM, and thermals.

## 1. Raw Headless Benchmark (No Device Required)

Run directly on Linux:

```bash
./tools/run-headless-bench.sh
```

This compiles `src/android/app/src/main/jni/perf_profiler.cpp` and `tools/bench_perf_profiler.cpp` with `g++ -std=c++20 -O3 -Wall -Wextra -Werror`, runs correctness assertions (empty window, 1%/0.1% low math, ring-buffer wrap-around, reset), and prints raw throughput.

### Reference Baseline (x86_64 Linux, `g++ -O3`)

```text
=== Azahar Android Headless Benchmark (PerfProfiler) ===
Correctness checks : PASS
RecordFrame        : 5000000 frames in 0.02 s | 3.05 ns/frame | 327.40 M frames/s
GetSnapshot (240)  : 25000 snaps in 0.04 s | 1.52 us/snap | 657524.34 snaps/s
ToJson             : 50000 calls in 0.06 s | 1.16 us/call | 188.21 MB/s
```

At 60 FPS (16.67 ms per frame), `RecordFrame` overhead is **~0.000018%** of one frame.

The `headless-bench` job in `.github/workflows/build.yml` runs this check automatically on every push and pull request.

## 2. On-Device `PerfProfiler` Metrics

`PerfProfiler` is thread-safe and exposes the same snapshot and recent frame-time history to the Android UI via JNI (`getPerfProfilerStats()` / `getPerfProfilerHistory()`). When the performance overlay is enabled, it displays average FPS, 1% low FPS, p95/p99 frametimes, and a live frametime graph.

Every **300 frames** (~5 seconds at 60 FPS), `EmuWindow_Android::ReportFrameWork()` also logs a structured JSON snapshot to Android logcat under `Frontend`:

```text
PerfProfiler: {"avg_fps":58.82,"avg_frame_ms":17.000,"low_1pct_fps":20.00,"low_01pct_fps":20.00,"p50_ms":16.667,"p95_ms":16.667,"p99_ms":17.000,"min_ms":16.667,"max_ms":50.000,"total_frames":100,"dropped_frames":1,"sample_count":100}
```

| Field | Meaning |
| --- | --- |
| `avg_fps` | Average FPS over the rolling 240-frame window |
| `avg_frame_ms` | Mean frame work duration (ms) |
| `low_1pct_fps` | FPS computed from the slowest 1% of frames (stutter indicator) |
| `low_01pct_fps` | FPS computed from the slowest 0.1% of frames (worst-case hitch) |
| `p50_ms` / `p95_ms` / `p99_ms` | Median, 95th, and 99th percentile frame times (ms) |
| `min_ms` / `max_ms` | Fastest and slowest frame in the window (ms) |
| `total_frames` | Total frames recorded since surface start |
| `dropped_frames` | Cumulative frames exceeding `1.15x` the target frame budget |

## 3. Running an On-Device Benchmark

When a phone is available with USB debugging enabled:

```bash
./tools/benchmark-android.sh 60
```

Pass a second argument to override the package name (for example `io.github.baba01hacker666.azahar.debug` or `io.github.baba01hacker666.azahar.play`). Results are saved to `benchmarks/<UTC_TIMESTAMP>/`:
- `device.txt` — Model, SoC, Android version, SDK, ABI
- `profiler.jsonl` — Raw machine-readable `PerfProfiler` JSON lines
- `gfxinfo_framestats.txt` — SurfaceFlinger/UI presentation timings
- `meminfo.txt` — RAM footprint snapshot
- `thermal_start.txt` / `thermal_end.txt` — Thermal throttling state before & after
