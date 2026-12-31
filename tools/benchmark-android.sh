#!/usr/bin/env bash
# Captures raw Android performance & profiler metrics for Azahar Android via adb.
# Usage: ./tools/benchmark-android.sh [duration_seconds] [package_name]
set -euo pipefail

DURATION="${1:-30}"
PACKAGE="${2:-io.github.baba01hacker666.azahar}"
STAMP="$(date -u +%Y%m%dT%H%M%SZ)"
OUT_DIR="benchmarks/${STAMP}"

if ! command -v adb >/dev/null 2>&1; then
    echo "error: adb not found in PATH" >&2
    exit 1
fi

mkdir -p "${OUT_DIR}"
echo "Capturing ${DURATION}s benchmark for ${PACKAGE} -> ${OUT_DIR}"

# Device & thermal baseline
{
    echo "timestamp=${STAMP}"
    echo "package=${PACKAGE}"
    echo "duration_s=${DURATION}"
    echo "model=$(adb shell getprop ro.product.model | tr -d '\r')"
    echo "soc=$(adb shell getprop ro.soc.model | tr -d '\r')"
    echo "android=$(adb shell getprop ro.build.version.release | tr -d '\r')"
    echo "sdk=$(adb shell getprop ro.build.version.sdk | tr -d '\r')"
    echo "abi=$(adb shell getprop ro.product.cpu.abi | tr -d '\r')"
} > "${OUT_DIR}/device.txt"

adb shell dumpsys thermalservice > "${OUT_DIR}/thermal_start.txt" 2>&1 || true
adb shell dumpsys gfxinfo "${PACKAGE}" reset >/dev/null 2>&1 || true
adb logcat -c

echo "Play your benchmark scene now... (${DURATION}s)"
timeout "${DURATION}" adb logcat -v brief | grep --line-buffered "PerfProfiler:" > "${OUT_DIR}/profiler.log" || true

adb shell dumpsys gfxinfo "${PACKAGE}" framestats > "${OUT_DIR}/gfxinfo_framestats.txt" 2>&1 || true
adb shell dumpsys meminfo "${PACKAGE}" > "${OUT_DIR}/meminfo.txt" 2>&1 || true
adb shell dumpsys thermalservice > "${OUT_DIR}/thermal_end.txt" 2>&1 || true

# Summarize JSON lines if present and jq is installed
if [[ -s "${OUT_DIR}/profiler.log" ]]; then
    grep -o '{.*}' "${OUT_DIR}/profiler.log" > "${OUT_DIR}/profiler.jsonl" || true
    echo "Captured $(wc -l < "${OUT_DIR}/profiler.jsonl") PerfProfiler snapshots."
    if command -v jq >/dev/null 2>&1; then
        echo "Latest snapshot:"
        tail -n 1 "${OUT_DIR}/profiler.jsonl" | jq .
    fi
else
    echo "No PerfProfiler log lines captured (make sure a game is actively rendering)."
fi

echo "Done! Results saved in ${OUT_DIR}"
