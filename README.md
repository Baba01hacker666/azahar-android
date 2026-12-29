# Azahar Android

**Azahar Android** is an Android-focused fork of [Azahar Emulator](https://github.com/azahar-emu/azahar) built specifically to optimize Nintendo 3DS emulation performance, usability, and new mobile-first features on Android devices.

*Azahar Android is not affiliated with or endorsed by Nintendo.*

## Goals

- **Android-first performance:** Faster frame pacing, lower input latency, optimized Vulkan/OpenGL ES rendering paths, and smoother shader compilation on ARM64 SoCs.
- **Better mobile ergonomics:** Refined touch controls, controller support, thermal/battery-friendly defaults, and streamlined per-game settings.
- **Android-only CI (Linux):** Streamlined GitHub Actions workflow running on `ubuntu-latest` that builds only Android (`vanilla` and `googleplay` on tags), with Windows, macOS, iOS, and libretro CI/scripts removed.
- **Faster Android builds:** Tuned Gradle and NDK/CMake defaults aimed at `arm64-v8a` and `x86_64` targets.
- **Upstream sync:** Based on [azahar-emu/azahar](https://github.com/azahar-emu/azahar), continuing the legacy of **Citra**.

## Roadmap

- [ ] ARM64 & NDK compiler/LTO performance tuning for `release` builds
- [ ] Pre-configured Vulkan / custom driver (`libadrenotools`) presets for Snapdragon, Mali, and Xclipse GPUs
- [ ] Expanded in-game performance overlay (frametime graph, thermal throttling & memory indicators)
- [ ] Improved async shader compilation and pipeline cache warm-up on Android
- [ ] Game-specific performance profiles and quick-toggle presets (Battery Saver / Balanced / Performance)
- [ ] Android-only CI workflow to build and publish signed/unsigned APKs faster

## Installation

### Releases (APK)

Download the latest APK from the [Releases](https://github.com/Baba01hacker666/azahar-android/releases) page.

There are two Android build variants:
- **Vanilla** *(recommended)*: Uses a faster direct file management approach not permitted on Google Play.
- **Google Play**: Compatible with Google Play's scoped storage restrictions.

### Obtainium

1. Download and install [Obtainium](https://github.com/ImranR98/Obtainium/releases).
2. Open Obtainium and tap **Add App**.
3. Enter `https://github.com/Baba01hacker666/azahar-android` as the **App Source URL**.
4. Tap **Add**, then **Install**, and choose your preferred variant.

## Minimum Requirements (Android)

```text
Operating System: Android 10.0+ (API 29, 64-bit)
CPU: Snapdragon 835 SoC or better (ARM64-v8a recommended)
GPU: OpenGL ES 3.2 or Vulkan 1.1 support
Memory: 2 GB RAM minimum, 4 GB+ recommended
```

## Building from Source (Android)

Prerequisites:
- Android Studio or Android SDK with API 37
- Android NDK `27.3.13750724`
- CMake `3.25.0+`
- JDK 17

```bash
cd src/android
./gradlew assembleVanillaRelease
```

For faster local iteration during development:

```bash
cd src/android
./gradlew assembleVanillaDebug
```

See [src/android/README.md](src/android/README.md) for Android-specific build tips and performance flags.

## Credits & Upstream

- Upstream emulator: [azahar-emu/azahar](https://github.com/azahar-emu/azahar)
- Original emulator legacy: **Citra**
- License: GPLv3 (see [LICENSE.txt](LICENSE.txt))
