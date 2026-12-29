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

## Next Up (High Impact)

- [ ] **Disable `ENABLE_SCRIPTING` on Android:** Decouple `enable_rpc_server` from `src/android/app/src/main/jni/config.cpp` and pass `-DENABLE_SCRIPTING=OFF`
- [ ] **Expand ADPF (`performance_hint.cpp`):** Support multi-thread hint sessions (CPU + renderer threads) and user-selectable power profiles (Battery / Balanced / Performance)
- [ ] **Vulkan & shader performance:** Improve async shader compilation, pipeline cache warm-up, and custom driver (`libadrenotools`) presets for Snapdragon/Mali/Xclipse
- [ ] **Prune `src/tests/` and unused `externals/`:** Audit which `externals/` folders are unused on Android Linux builds and safely trim them

## Later (Features & UX)

- [ ] Expanded in-game performance overlay (frametime graph, thermal throttling, memory usage)
- [ ] Streamlined per-game performance profiles and quick-toggle presets
- [ ] ARM64-specific compiler/LTO profiling & benchmarks across real Android devices
