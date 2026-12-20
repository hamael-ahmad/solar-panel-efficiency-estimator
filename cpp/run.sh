#!/usr/bin/env bash
# ============================================================================
#  run.sh - start the Solar Panel Efficiency Estimator
#
#  Usage:
#    ./run.sh
#
#  Build the program first with ./build.sh.
# ============================================================================

set -euo pipefail

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BINARY="$PROJECT_DIR/bin/solar_estimator"
RUNTIME_DIR="$PROJECT_DIR/runtime"
CANONICAL_WEATHER="$PROJECT_DIR/../data/weather_monthly.csv"

if [[ ! -x "$BINARY" ]]; then
    echo "Program not found. Build it first:" >&2
    printf '  "%s/build.sh"\n' "$PROJECT_DIR" >&2
    exit 1
fi

# The original console code reads/writes filenames relative to its working
# directory. Keep those files separate from the tracked historical dataset.
mkdir -p "$RUNTIME_DIR"
if [[ ! -e "$RUNTIME_DIR/weather_monthly.csv" ]]; then
    if [[ ! -f "$CANONICAL_WEATHER" ]]; then
        echo "Canonical weather dataset not found: $CANONICAL_WEATHER" >&2
        exit 1
    fi
    cp "$CANONICAL_WEATHER" "$RUNTIME_DIR/weather_monthly.csv"
fi
cd "$RUNTIME_DIR"

# Forward command-line arguments, including the existing --test option.
exec "$BINARY" "$@"
