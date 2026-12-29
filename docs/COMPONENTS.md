# Component Guide & Audit

Use this guide to quickly see what every remaining directory does, whether Android needs it, and where to look for future removals or performance wins.

## `src/` Components

| Directory | Status | What It Does | Removal / Improvement Notes |
| --- | --- | --- | --- |
| `src/android/` | **Essential** | Kotlin/Java UI, resources, Gradle build, and JNI bridge (`libcitra-android.so`). | Primary home for new mobile features, overlay stats, and build speed tuning. |
| `src/common/` | **Essential** | Shared logging, threading, filesystem, math, settings keys (`setting_keys.h`), and utilities. | Audit desktop-only helpers; tune hot paths (file I/O, locking, string formatting). |
| `src/core/` | **Essential** | Nintendo 3DS CPU/JIT (Dynarmic), memory, HLE services, loaders, cheats, save states. | Largest performance lever: ARM64 JIT tuning, cache behavior, async loaders. |
| `src/video_core/` | **Essential** | PICA200 emulation, shader compiler, Vulkan renderer, OpenGL ES renderer. | Highest-impact optimization area: async shader compilation, pipeline cache warm-up, Vulkan driver quirks. |
| `src/audio_core/` | **Essential** | DSP emulation, resampling, and audio sinks (Cubeb, OpenAL). | `libretro_*` files are only compiled when `ENABLE_LIBRETRO=ON`. Evaluate whether OpenAL can become optional on Android if Cubeb covers all devices. |
| `src/input_common/` | **Essential** | Input mapping, motion sensors, analog/button handling. | Desktop-specific input backends (e.g. SDL2/libusb) are disabled via CMake flags. |
| `src/network/` | **Essential (Multiplayer)** | Local/room wireless multiplayer emulation. | Links against `src/web_service/`. Keep unless multiplayer is intentionally removed. |
| `src/web_service/` | **Keep (Linked)** | JSON/HTTP helpers for announcing/listing multiplayer rooms. | Required by `src/network/CMakeLists.txt` and `src/core/CMakeLists.txt`. |
| `src/tests/` | **Disabled in Android build** | Unit tests (Catch2). | Disabled via `-DENABLE_TESTS=OFF` in `src/android/app/build.gradle.kts`. Can be deleted later if tests are not run in this fork. |

## `src/android/app/src/main/jni/` Components

| File / Folder | Purpose | Improvement Opportunities |
| --- | --- | --- |
| `native.cpp` | Main JNI entry points between Kotlin/Java and C++ core. | Break up large lifecycle functions if adding new features. |
| `config.cpp`, `default_ini.h` | Maps Android preferences to core settings. | `enable_rpc_server` is exposed in Android settings UI (`BooleanSetting.kt`, `SettingsFragmentPresenter.kt`). Keep unless removing the RPC Server toggle from Android UI. |
| `performance_hint.cpp` / `.h` | Android ADPF (`APerformanceHintManager`) wrapper. | Now supports Android 14+ multi-thread sessions (`AddThread` via `APerformanceHint_setThreads`), preferred update rate lookup, and frame counter introspection. |
| `perf_profiler.cpp` / `.h` | Zero-allocation rolling frame-time profiler (240-frame ring buffer). | Wired into `EmuWindow_Android::ReportFrameWork()`. Logs JSON snapshots every 300 frames (`PerfProfiler: {...}`). Unit-tested on Linux with `g++`. |
| `emu_window/` | Connects `ANativeWindow` to Vulkan/GLES renderer. | Audit swapchain recreation, surface resizing, and frame pacing. |
| `input_manager.cpp`, `ndk_motion.cpp` | Controller, touch, and gyro/accel input handling. | Reduce input-to-frame latency and add per-game touch layout improvements. |
| `applets/`, `camera/`, `cheats/`, `multiplayer/` | Android implementations of 3DS system applets, camera, cheats, and rooms. | Feature expansion targets (cheat UI, camera reliability). |
| `id_cache.cpp`, `game_info.cpp`, `system_save_game.cpp`, `native_log.cpp` | JNI class/method ID caching, ROM metadata, system saves, and logcat bridge. | Keep `id_cache` lean to minimize JNI lookup overhead. |

## Already Removed (Cleanup History)

- **Frontends:** `src/citra_qt/`, `src/citra_cli/`, `src/citra_meta/`, `src/citra_libretro/`, `src/citra_room/`, `src/citra_room_standalone/`, `src/installer/`
- **Desktop/macOS/Windows assets & CI:** `dist/apple/`, `dist/qt_themes/`, `dist/azahar.ico`, `dist/azahar.manifest`, `dist/azahar.desktop`, `dist/azahar-room.desktop`, `dist/org.azahar_emu.Azahar.xml`, `docker/`, `CMakeModules/BundleTarget.cmake`, `src/android/gradlew.bat`, non-Android `.ci/` scripts and `.github/workflows/{libretro,transifex}.yml`, `AI-POLICY.md`

## Top Candidates to Investigate Next

1. **Feral `gamemode` (done):** Now excluded from Android builds via `UNIX AND NOT APPLE AND NOT ANDROID` in `externals/CMakeLists.txt` and `src/common/CMakeLists.txt`.
2. **`ENABLE_SCRIPTING` (done):** Now disabled via `-DENABLE_SCRIPTING=OFF` in `build.gradle.kts` (`RPC::Server` is compiled out in `src/core/core.cpp`). The Android UI toggle can be removed in a follow-up cleanup.
3. **Audit `externals/`:** `catch2`, `libusb`, `sdl2`, `discord-rpc`, `libretro-common`, and `gamemode` are skipped on Android; `oaknut` is ARM64-only, `xbyak` is x86_64-only, and `libadrenotools` is Android ARM64-only.
4. **Evaluate audio backends:** Confirm whether both Cubeb and OpenAL are needed on Android or if one can be removed to shrink APK size and build time.
5. **Hook renderer thread TID into ADPF:** Call `performance_hint->AddThread(tid)` once the Vulkan/GLES presentation thread is active on Android 14+.
6. **Surface `PerfProfiler` stats in UI:** Expose `PerfProfiler::Snapshot` via JNI so the in-game overlay can render live 1% low FPS and frametime graphs.
