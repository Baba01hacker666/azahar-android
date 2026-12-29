// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

// Raw headless benchmark & correctness harness for PerfProfiler.
// Runs on Linux with no Android SDK or physical device required.

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "perf_profiler.h"

namespace {

using Clock = std::chrono::steady_clock;

void RunCorrectnessChecks() {
    PerfProfiler p;
    const auto empty = p.GetSnapshot();
    assert(empty.sample_count == 0);
    assert(empty.total_frames == 0);
    assert(empty.avg_fps == 0.0);

    const auto target = std::chrono::nanoseconds(16'666'667); // 60 FPS budget
    for (int i = 0; i < 99; ++i) {
        p.RecordFrame(target, target);
    }
    p.RecordFrame(std::chrono::milliseconds(50), target);

    const auto s = p.GetSnapshot();
    assert(s.sample_count == 100);
    assert(s.total_frames == 100);
    assert(s.dropped_frames == 1);
    assert(std::abs(s.low_1pct_fps - 20.0) < 0.05);
    assert(std::abs(s.low_01pct_fps - 20.0) < 0.05);
    assert(std::abs(s.min_ms - 16.666667) < 0.01);
    assert(std::abs(s.max_ms - 50.0) < 0.01);
    assert(s.avg_fps > 58.0 && s.avg_fps < 59.5);

    // Wrap-around check past kWindowSize
    for (std::size_t i = 0; i < PerfProfiler::kWindowSize + 50; ++i) {
        p.RecordFrame(target, target);
    }
    const auto wrapped = p.GetSnapshot();
    assert(wrapped.sample_count == PerfProfiler::kWindowSize);
    assert(wrapped.total_frames == 100 + PerfProfiler::kWindowSize + 50);

    p.Reset();
    assert(p.GetTotalFrames() == 0);
    assert(p.GetSnapshot().sample_count == 0);
}

} // Anonymous namespace

int main() {
    RunCorrectnessChecks();

    // Deterministic synthetic workload: mostly 60 FPS frames with occasional shader-compile spikes
    constexpr std::size_t kRecordIterations = 5'000'000;
    constexpr std::size_t kSnapshotIterations = 25'000;
    constexpr std::size_t kJsonIterations = 50'000;
    const auto target = std::chrono::nanoseconds(16'666'667);

    std::mt19937_64 rng(0xA2A4A8C0FFEEULL);
    std::uniform_int_distribution<int> spike_dist(0, 99);
    std::uniform_int_distribution<std::int64_t> normal_ns(14'500'000, 17'200'000);
    std::uniform_int_distribution<std::int64_t> spike_ns(24'000'000, 65'000'000);

    std::vector<std::chrono::nanoseconds> workload(4096);
    for (auto& ft : workload) {
        ft = std::chrono::nanoseconds(spike_dist(rng) < 3 ? spike_ns(rng) : normal_ns(rng));
    }

    PerfProfiler profiler;

    // 1. Raw RecordFrame throughput
    const auto t0 = Clock::now();
    for (std::size_t i = 0; i < kRecordIterations; ++i) {
        profiler.RecordFrame(workload[i & (workload.size() - 1)], target);
    }
    const auto t1 = Clock::now();
    const double record_s = std::chrono::duration<double>(t1 - t0).count();
    const double record_ns_per_op = (record_s * 1e9) / static_cast<double>(kRecordIterations);
    const double record_mops = static_cast<double>(kRecordIterations) / record_s / 1e6;

    // 2. Raw GetSnapshot latency (full 240-sample sort + percentiles + 1%/0.1% lows)
    volatile double sink = 0.0;
    const auto t2 = Clock::now();
    PerfProfiler::Snapshot last_snap{};
    for (std::size_t i = 0; i < kSnapshotIterations; ++i) {
        last_snap = profiler.GetSnapshot();
        sink += last_snap.avg_fps;
    }
    const auto t3 = Clock::now();
    const double snap_s = std::chrono::duration<double>(t3 - t2).count();
    const double snap_us_per_op = (snap_s * 1e6) / static_cast<double>(kSnapshotIterations);
    const double snap_per_sec = static_cast<double>(kSnapshotIterations) / snap_s;

    // 3. Raw JSON serialization throughput
    std::size_t total_json_bytes = 0;
    const auto t4 = Clock::now();
    std::string last_json;
    for (std::size_t i = 0; i < kJsonIterations; ++i) {
        last_json = last_snap.ToJson();
        total_json_bytes += last_json.size();
    }
    const auto t5 = Clock::now();
    const double json_s = std::chrono::duration<double>(t5 - t4).count();
    const double json_us_per_op = (json_s * 1e6) / static_cast<double>(kJsonIterations);
    const double json_mb_per_s = (static_cast<double>(total_json_bytes) / (1024.0 * 1024.0)) / json_s;

    (void)sink;

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "=== Azahar Android Headless Benchmark (PerfProfiler) ===\n";
    std::cout << "Correctness checks : PASS\n";
    std::cout << "RecordFrame        : " << kRecordIterations << " frames in " << record_s << " s"
              << " | " << record_ns_per_op << " ns/frame | " << record_mops << " M frames/s\n";
    std::cout << "GetSnapshot (240)  : " << kSnapshotIterations << " snaps in " << snap_s << " s"
              << " | " << snap_us_per_op << " us/snap | " << snap_per_sec << " snaps/s\n";
    std::cout << "ToJson             : " << kJsonIterations << " calls in " << json_s << " s"
              << " | " << json_us_per_op << " us/call | " << json_mb_per_s << " MB/s\n";
    std::cout << "Sample JSON        : " << last_json << "\n";
    return 0;
}
