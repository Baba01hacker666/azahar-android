# Azahar Android Roadmap

## Completed

- [x] Fork repository as `Baba01hacker666/azahar-android`
- [x] Rewrite root `README.md` and add `src/android/README.md` focused on Android
- [x] Tune Gradle build performance (`-Xmx4096m`, parallel builds, build cache, VFS watch)
- [x] Replace multi-platform CI with Android-only Linux workflow (`.github/workflows/build.yml`)
- [x] Remove Windows, macOS, iOS, libretro, Docker, Qt, CLI, room, and installer code/assets
- [x] Remove `AI-POLICY.md`
- [x] Disable unused Android CMake targets (`-DENABLE_TESTS=OFF`, `-DENABLE_LIBUSB=OFF`, `-DENABLE_QT_TRANSLATION=OFF`)
- [x] Add architecture, component audit, and roadmap docs under `docs/`
- [x] Upgrade `PerformanceHintSession` (`performance_hint.{h,cpp}`) with Android 14+ multi-thread ADPF API (`AddThread`), preferred update rate lookup, and reported frame tracking
- [x] Add zero-allocation `PerfProfiler` (`perf_profiler.{h,cpp}`) wired into `EmuWindow_Android::ReportFrameWork()` with FPS, 1%/0.1% lows, percentiles, dropped frames, and JSON snapshots (verified with host `g++` unit test)
- [x] Add `tools/benchmark-android.sh` and `docs/BENCHMARKS.md` for repeatable raw `adb` benchmarks
- [x] Disable `ENABLE_SCRIPTING` on Android (`-DENABLE_SCRIPTING=OFF` in `build.gradle.kts`, compiling out `RPC::Server`)
- [x] Guard desktop Linux Feral `gamemode` out of Android builds (`externals/CMakeLists.txt` & `src/common/CMakeLists.txt`)
- [x] Add raw headless C++ benchmark suite (`tools/bench_perf_profiler.cpp`, `tools/run-headless-bench.sh`) and `headless-bench` CI job

## Next Up (High Impact)

- [x] **Attach renderer thread TID to ADPF:** GLES present thread, Vulkan present thread, and Vulkan scheduler worker thread now register with `EmuWindow_Android::RegisterRenderThread()` (queued until the ADPF session exists, then attached via `AddThread`). `PerformanceHintSession` is thread-safe.
- [x] **Expose `PerfProfiler` to Kotlin UI:** Added thread-safe `PerfProfiler` snapshot/history accessors, JNI `getPerfProfilerStats`/`getPerfProfilerHistory`, overlay text for 1% low FPS and p95/p99 frametimes, and a frametime graph view (`PerfOverlayGraphView`).
- [x] **Vulkan & shader performance:** Async shader compilation now defaults on, glslang initialization is thread-safe for worker pools, worker pools are capped to leave CPU headroom, shader cache maps are pre-reserved during warm-up, and the GPU driver manager detects Snapdragon/Adreno, Mali, and Xclipse presets.
- [x] **Optional UI cleanup:** Removed the "Enable RPC Server" toggle from Android settings (`BooleanSetting` and `SettingsFragmentPresenter`) since `ENABLE_SCRIPTING=OFF`.

## Later (Features & UX)

- [ ] Streamlined per-game performance profiles (Battery / Balanced / Performance)
- [ ] ARM64-specific compiler/LTO profiling & real-device benchmarks using `tools/benchmark-android.sh`
