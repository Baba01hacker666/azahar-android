// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#pragma once

#include <chrono>
#include <cstdint>
#include <mutex>
#include <vector>

struct APerformanceHintSession;

// Represents an ADPF hint session (APerformanceHint, Android 13 and later).
// Supports dynamically attaching additional worker threads on Android 14+.
class PerformanceHintSession {
public:
    explicit PerformanceHintSession(std::chrono::nanoseconds target);
    ~PerformanceHintSession();

    PerformanceHintSession(const PerformanceHintSession&) = delete;
    PerformanceHintSession& operator=(const PerformanceHintSession&) = delete;

    /// Reports the duration of the last frame's work, and the target duration for the next one.
    void ReportWork(std::chrono::nanoseconds actual, std::chrono::nanoseconds target);

    /// Attaches an additional worker thread (e.g., renderer thread) to the hint session.
    /// Returns true if the thread set was updated (requires Android 14+
    /// APerformanceHint_setThreads).
    bool AddThread(int32_t tid);

    /// Returns true if an active ADPF session was successfully created.
    bool IsActive() const {
        std::scoped_lock lock{mutex};
        return session != nullptr;
    }

    /// Returns the number of frames reported to this session.
    std::uint64_t GetReportedFrames() const {
        std::scoped_lock lock{mutex};
        return reported_frames;
    }

    /// Returns the number of thread IDs registered with this session.
    std::size_t GetTrackedThreadCount() const {
        std::scoped_lock lock{mutex};
        return thread_ids.size();
    }

    /// Returns the device's preferred ADPF update rate in nanoseconds, or -1 if unavailable.
    std::int64_t GetPreferredUpdateRateNanos() const {
        std::scoped_lock lock{mutex};
        return preferred_update_rate_ns;
    }

private:
    mutable std::mutex mutex;
    APerformanceHintSession* session{};
    std::chrono::nanoseconds current_target{};
    std::vector<int32_t> thread_ids;
    std::uint64_t reported_frames{};
    std::int64_t preferred_update_rate_ns{-1};
};
