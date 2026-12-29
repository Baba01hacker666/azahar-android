# Azahar Android Module

This directory contains the Android Gradle project for **Azahar Android**.

## Variants & Build Types

- **Product Flavors**
  - `vanilla` *(default)*: Full file access, fastest storage I/O.
  - `googlePlay`: Scoped-storage compatible variant.
- **Build Types**
  - `release`: Minified and resource-shrunk release APK (`isMinifyEnabled = true`, `isShrinkResources = true`).
  - `relWithDebInfo`: Release-speed build with debug symbols and `.debug` application ID suffix.
  - `relWithDebInfoLite`: Non-debuggable release-like build suited for hardened malloc devices (e.g., GrapheneOS).
  - `debug`: Standard debug build for local development.

## Build Performance Settings

`gradle.properties` is tuned for faster Android builds:
- Increased JVM heap (`-Xmx4096m`) for Kotlin, R8, and resource shrinking.
- Parallel project execution (`org.gradle.parallel=true`).
- Build cache enabled (`org.gradle.caching=true`).
- Virtual file system watching enabled (`org.gradle.vfs.watch=true`).

## Key Native Flags

Defined in `app/build.gradle.kts`:
- `-DENABLE_QT=0` / `-DENABLE_SDL2=0` (Android-only build, desktop frontends disabled)
- `-DANDROID_ARM_NEON=true` (enables NEON SIMD optimizations on ARM)
- `-DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON` (Android 15+ 16 KiB page size compatibility)
- `-DENABLE_GDBSTUB=OFF` (reduces overhead and binary size)
