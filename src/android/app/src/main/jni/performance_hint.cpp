// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv3 or any later version
// Refer to the LICENSE.txt file included.

#include <algorithm>
#include <cstdint>
#include <dlfcn.h>
#include <unistd.h>
#include "common/logging/log.h"
#include "jni/performance_hint.h"

struct APerformanceHintManager;

namespace {

struct HintApi {
    APerformanceHintManager* (*get_manager)();
    APerformanceHintSession* (*create_session)(APerformanceHintManager*, const int32_t*, size_t,
                                               int64_t);
    int (*update_target)(APerformanceHintSession*, int64_t);
    int (*report_actual)(APerformanceHintSession*, int64_t);
    void (*close_session)(APerformanceHintSession*);
    // Optional Android 14+ / API 34+ APIs
    int (*set_threads)(APerformanceHintSession*, const int32_t*, size_t);
    int64_t (*get_preferred_rate)(APerformanceHintManager*);

    bool Load() {
        void* lib = dlopen("libandroid.so", RTLD_NOW);
        if (!lib) {
            return false;
        }
        get_manager =
            reinterpret_cast<decltype(get_manager)>(dlsym(lib, "APerformanceHint_getManager"));
        create_session = reinterpret_cast<decltype(create_session)>(
            dlsym(lib, "APerformanceHint_createSession"));
        update_target = reinterpret_cast<decltype(update_target)>(
            dlsym(lib, "APerformanceHint_updateTargetWorkDuration"));
        report_actual = reinterpret_cast<decltype(report_actual)>(
            dlsym(lib, "APerformanceHint_reportActualWorkDuration"));
        close_session =
            reinterpret_cast<decltype(close_session)>(dlsym(lib, "APerformanceHint_closeSession"));
        set_threads =
            reinterpret_cast<decltype(set_threads)>(dlsym(lib, "APerformanceHint_setThreads"));
        get_preferred_rate = reinterpret_cast<decltype(get_preferred_rate)>(
            dlsym(lib, "APerformanceHint_getPreferredUpdateRateNanos"));
        return get_manager && create_session && update_target && report_actual && close_session;
    }
};

const HintApi* GetApi() {
    static HintApi api{};
    static const bool loaded = api.Load();
    return loaded ? &api : nullptr;
}

} // Anonymous namespace

PerformanceHintSession::PerformanceHintSession(std::chrono::nanoseconds target)
    : current_target{target} {
    const HintApi* api = GetApi();
    if (!api) {
        LOG_INFO(Frontend, "Performance hint sessions are not available");
        return;
    }
    APerformanceHintManager* manager = api->get_manager();
    const int32_t tid = gettid();
    thread_ids.push_back(tid);
    if (manager) {
        if (api->get_preferred_rate) {
            preferred_update_rate_ns = api->get_preferred_rate(manager);
        }
        session =
            api->create_session(manager, thread_ids.data(), thread_ids.size(), target.count());
    }
    if (session) {
        LOG_INFO(Frontend,
                 "Performance hint session created (tid={}, target={} us, preferred_rate={} us, "
                 "multi_thread={})",
                 tid, target.count() / 1000, preferred_update_rate_ns / 1000,
                 api->set_threads != nullptr);
    } else {
        LOG_WARNING(Frontend, "Could not create a performance hint session");
    }
}

PerformanceHintSession::~PerformanceHintSession() {
    std::scoped_lock lock{mutex};
    if (session) {
        GetApi()->close_session(session);
    }
}

bool PerformanceHintSession::AddThread(int32_t tid) {
    std::scoped_lock lock{mutex};
    if (!session || tid <= 0) {
        return false;
    }
    if (std::find(thread_ids.begin(), thread_ids.end(), tid) != thread_ids.end()) {
        return true;
    }
    const HintApi* api = GetApi();
    if (!api || !api->set_threads) {
        return false;
    }
    thread_ids.push_back(tid);
    const int rc = api->set_threads(session, thread_ids.data(), thread_ids.size());
    if (rc != 0) {
        thread_ids.pop_back();
        LOG_WARNING(Frontend, "APerformanceHint_setThreads failed (tid={}, rc={})", tid, rc);
        return false;
    }
    LOG_INFO(Frontend, "Added worker thread {} to ADPF session (total={})", tid, thread_ids.size());
    return true;
}

void PerformanceHintSession::ReportWork(std::chrono::nanoseconds actual,
                                        std::chrono::nanoseconds target) {
    std::scoped_lock lock{mutex};
    if (!session) {
        return;
    }
    const HintApi* api = GetApi();
    if (target.count() > 0 && target != current_target) {
        api->update_target(session, target.count());
        current_target = target;
    }
    if (actual.count() > 0) {
        api->report_actual(session, actual.count());
        ++reported_frames;
    }
}
