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
BINARY="$PROJECT_DIR/solar_estimator"

if [[ ! -x "$BINARY" ]]; then
    echo "Program not found. Build it first:" >&2
    echo "  ./build.sh" >&2
    exit 1
fi

cd "$PROJECT_DIR"

# "$@" lets us add options later (for example --server for the web app).
exec "$BINARY" "$@"
