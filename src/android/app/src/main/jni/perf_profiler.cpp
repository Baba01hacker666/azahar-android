// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include "perf_profiler.h"

namespace {

double NsToMs(double ns) {
    return ns / 1'000'000.0;
}

double MsToFps(double ms) {
    return ms > 0.0 ? (1000.0 / ms) : 0.0;
}

double PercentileSorted(const std::int64_t* sorted, std::size_t count, double p) {
    if (count == 0) {
        return 0.0;
    }
    const double idx = p * static_cast<double>(count - 1);
    const auto lo = static_cast<std::size_t>(std::floor(idx));
    const auto hi = static_cast<std::size_t>(std::ceil(idx));
    if (lo == hi) {
        return static_cast<double>(sorted[lo]);
    }
    const double frac = idx - static_cast<double>(lo);
    return static_cast<double>(sorted[lo]) * (1.0 - frac) + static_cast<double>(sorted[hi]) * frac;
}

double WorstPercentAvgNs(const std::int64_t* sorted, std::size_t count, double fraction) {
    if (count == 0) {
        return 0.0;
    }
    const std::size_t worst_n = std::max<std::size_t>(
        1, static_cast<std::size_t>(std::ceil(static_cast<double>(count) * fraction)));
    double sum = 0.0;
    for (std::size_t i = count - worst_n; i < count; ++i) {
        sum += static_cast<double>(sorted[i]);
    }
    return sum / static_cast<double>(worst_n);
}

} // Anonymous namespace

std::string PerfProfiler::Snapshot::ToJson() const {
    char buf[512];
    std::snprintf(
        buf, sizeof(buf),
        "{\"avg_fps\":%.2f,\"avg_frame_ms\":%.3f,\"low_1pct_fps\":%.2f,\"low_01pct_fps\":%.2f,"
        "\"p50_ms\":%.3f,\"p95_ms\":%.3f,\"p99_ms\":%.3f,\"min_ms\":%.3f,\"max_ms\":%.3f,"
        "\"total_frames\":%llu,\"dropped_frames\":%llu,\"sample_count\":%zu}",
        avg_fps, avg_frame_ms, low_1pct_fps, low_01pct_fps, p50_ms, p95_ms, p99_ms, min_ms, max_ms,
        static_cast<unsigned long long>(total_frames),
        static_cast<unsigned long long>(dropped_frames), sample_count);
    return std::string(buf);
}

void PerfProfiler::RecordFrame(std::chrono::nanoseconds frame_time,
                               std::chrono::nanoseconds target_time) {
    const std::int64_t ns = frame_time.count();
    if (ns <= 0) {
        return;
    }
    std::scoped_lock lock{mutex};
    samples_ns[write_index] = ns;
    write_index = (write_index + 1) % kWindowSize;
    if (sample_count < kWindowSize) {
        ++sample_count;
    }
    ++total_frames;

    if (target_time.count() > 0 &&
        static_cast<double>(ns) >
            static_cast<double>(target_time.count()) * kDropThresholdMultiplier) {
        ++dropped_frames;
    }
}

void PerfProfiler::Reset() {
    std::scoped_lock lock{mutex};
    samples_ns.fill(0);
    write_index = 0;
    sample_count = 0;
    total_frames = 0;
    dropped_frames = 0;
}

PerfProfiler::Snapshot PerfProfiler::GetSnapshot() const {
    std::scoped_lock lock{mutex};
    Snapshot snap{};
    snap.total_frames = total_frames;
    snap.dropped_frames = dropped_frames;
    snap.sample_count = sample_count;
    if (sample_count == 0) {
        return snap;
    }

    std::array<std::int64_t, kWindowSize> sorted{};
    double sum_ns = 0.0;
    for (std::size_t i = 0; i < sample_count; ++i) {
        sorted[i] = samples_ns[i];
        sum_ns += static_cast<double>(samples_ns[i]);
    }
    std::sort(sorted.begin(), sorted.begin() + static_cast<std::ptrdiff_t>(sample_count));

    const double avg_ns = sum_ns / static_cast<double>(sample_count);
    snap.avg_frame_ms = NsToMs(avg_ns);
    snap.avg_fps = MsToFps(snap.avg_frame_ms);
    snap.low_1pct_fps = MsToFps(NsToMs(WorstPercentAvgNs(sorted.data(), sample_count, 0.01)));
    snap.low_01pct_fps = MsToFps(NsToMs(WorstPercentAvgNs(sorted.data(), sample_count, 0.001)));
    snap.p50_ms = NsToMs(PercentileSorted(sorted.data(), sample_count, 0.50));
    snap.p95_ms = NsToMs(PercentileSorted(sorted.data(), sample_count, 0.95));
    snap.p99_ms = NsToMs(PercentileSorted(sorted.data(), sample_count, 0.99));
    snap.min_ms = NsToMs(static_cast<double>(sorted[0]));
    snap.max_ms = NsToMs(static_cast<double>(sorted[sample_count - 1]));
    return snap;
}

std::vector<double> PerfProfiler::GetRecentFrameTimesMs() const {
    std::scoped_lock lock{mutex};
    std::vector<double> history;
    history.reserve(sample_count);
    if (sample_count == 0) {
        return history;
    }
    const std::size_t start = sample_count < kWindowSize ? 0 : write_index % kWindowSize;
    for (std::size_t i = 0; i < sample_count; ++i) {
        const std::size_t index = (start + i) % kWindowSize;
        history.push_back(NsToMs(static_cast<double>(samples_ns[index])));
    }
    return history;
}
