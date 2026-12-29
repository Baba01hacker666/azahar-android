# Android Benchmarking & Profiling Guide

Azahar Android includes a zero-allocation rolling frame-time profiler (`src/android/app/src/main/jni/perf_profiler.{h,cpp}`) wired directly into `EmuWindow_Android::ReportFrameWork()`.

## What It Measures

Every **300 frames** (~5 seconds at 60 FPS), the profiler logs a structured JSON snapshot to Android logcat under `Frontend`:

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

## Running a Device Benchmark

Connect an Android device with USB debugging enabled, launch a game, and run:

```bash
./tools/benchmark-android.sh 60
```

Optional second argument overrides the package name (for example `org.azahar_emu.azahar.debug` or `io.github.lime3ds.android`):

```bash
./tools/benchmark-android.sh 60 org.azahar_emu.azahar.debug
```

Results are saved to `benchmarks/<UTC_TIMESTAMP>/`:
- `device.txt` — Model, SoC, Android version, SDK, ABI
- `profiler.jsonl` — Raw machine-readable `PerfProfiler` JSON lines
- `gfxinfo_framestats.txt` — SurfaceFlinger/UI presentation timings
- `meminfo.txt` — RAM footprint snapshot
- `thermal_start.txt` / `thermal_end.txt` — Thermal throttling state before & after

## Host Unit Test for `PerfProfiler`

You can verify the profiler math locally on Linux without an Android SDK:

```bash
g++ -std=c++20 -Wall -Wextra -Werror -Isrc/android/app/src/main/jni \
  src/android/app/src/main/jni/perf_profiler.cpp test_perf_profiler.cpp -o /tmp/test_perf_profiler
/tmp/test_perf_profiler
```
