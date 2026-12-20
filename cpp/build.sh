#!/usr/bin/env bash
# ============================================================================
#  build.sh - compile the Solar Panel Efficiency Estimator
#
#  Usage:
#    ./build.sh
#
#  It uses a normal g++ when available. Inside the Flatpak VS Code sandbox,
#  it automatically falls back to the C++ compiler in the Flatpak SDK.
# ============================================================================

set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SOURCES=(src/main.cpp src/solar_engine.cpp src/advanced_engine.cpp src/engine_self_test.cpp src/weather_data.cpp src/input.cpp src/console_ui.cpp src/reports.cpp)
OUTPUT_FILE="bin/solar_estimator"
FLAGS=(-std=c++17 -Wall -Wextra -pedantic -Iinclude)

cd "$PROJECT_DIR"
mkdir -p bin

echo "=============================================="
echo " Building Solar Panel Efficiency Estimator"
echo "=============================================="

if command -v g++ >/dev/null 2>&1; then
    echo "Compiler : $(command -v g++)"
    g++ "${FLAGS[@]}" "${SOURCES[@]}" -o "$OUTPUT_FILE"
elif command -v flatpak-spawn >/dev/null 2>&1; then
    echo "Compiler : Flatpak SDK (host fallback)"

    SDK_DIR="$(flatpak-spawn --host bash -c \
        'ls -d /var/lib/flatpak/runtime/org.freedesktop.Sdk/x86_64/*/active/files 2>/dev/null | sort -V | tail -n 1')"

    if [[ -z "$SDK_DIR" ]]; then
        echo "Error: g++ was not found and the Flatpak SDK could not be located." >&2
        echo "Install a compiler with: sudo dnf install gcc-c++" >&2
        exit 1
    fi

    # Run the SDK compiler in a minimal bwrap container that only sees the
    # project folder. This avoids changing the host system.
    flatpak-spawn --host bash -c '
        set -e
        PROJECT_DIR="$1"
        SDK_DIR="$2"
        bwrap --bind "$PROJECT_DIR" /work --chdir /work \
            --ro-bind "$SDK_DIR" /usr \
            --symlink usr/bin /bin \
            --symlink usr/lib /lib \
            --symlink usr/lib64 /lib64 \
            --ro-bind "$SDK_DIR/etc" /etc \
            --proc /proc --dev /dev \
            /usr/bin/g++ -std=c++17 -Wall -Wextra -pedantic \
            -Iinclude src/main.cpp src/solar_engine.cpp src/advanced_engine.cpp src/engine_self_test.cpp src/weather_data.cpp src/input.cpp src/console_ui.cpp src/reports.cpp -o bin/solar_estimator
    ' solar-build "$PROJECT_DIR" "$SDK_DIR"
else
    echo "Error: no C++ compiler was found." >&2
    echo "Install one with: sudo dnf install gcc-c++" >&2
    exit 1
fi

if [[ ! -x "$OUTPUT_FILE" ]]; then
    echo "Error: the build finished but $OUTPUT_FILE was not created." >&2
    exit 1
fi

echo "----------------------------------------------"
echo "Build successful: $PROJECT_DIR/$OUTPUT_FILE"
printf 'Run it with:      "%s/run.sh"\n' "$PROJECT_DIR"
