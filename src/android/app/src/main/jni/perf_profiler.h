// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

/// Zero-allocation rolling frame-time profiler for Android benchmarks.
/// Computes FPS, 1% / 0.1% lows, percentiles, and dropped frames on demand.
class PerfProfiler {
public:
    static constexpr std::size_t kWindowSize = 240;
    static constexpr double kDropThresholdMultiplier = 1.15;

    struct Snapshot {
        double avg_fps{};
        double avg_frame_ms{};
        double low_1pct_fps{};
        double low_01pct_fps{};
        double p50_ms{};
        double p95_ms{};
        double p99_ms{};
        double min_ms{};
        double max_ms{};
        std::uint64_t total_frames{};
        std::uint64_t dropped_frames{};
        std::size_t sample_count{};

        std::string ToJson() const;
    };

    /// Records one completed frame duration. Performs zero heap allocations.
    void RecordFrame(std::chrono::nanoseconds frame_time, std::chrono::nanoseconds target_time);

    /// Resets all ring-buffer samples and cumulative counters.
    void Reset();

    /// Computes a statistical snapshot over the current ring buffer window.
    Snapshot GetSnapshot() const;

    /// Returns the frame times (in milliseconds) in the window, oldest to newest.
    std::vector<double> GetRecentFrameTimesMs() const;

    /// Returns total frames recorded since creation or last Reset().
    std::uint64_t GetTotalFrames() const {
        std::scoped_lock lock{mutex};
        return total_frames;
    }

private:
    mutable std::mutex mutex;
    std::array<std::int64_t, kWindowSize> samples_ns{};
    std::size_t write_index{};
    std::size_t sample_count{};
    std::uint64_t total_frames{};
    std::uint64_t dropped_frames{};
};
