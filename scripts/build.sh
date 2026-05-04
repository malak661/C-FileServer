#!/usr/bin/env bash
# =============================================================================
# build.sh — Configure, build, and optionally run the C++ File Server.
#

# Usage:
#   ./scripts/build.sh              # Build only (Release)
#   ./scripts/build.sh --debug      # Build in Debug mode
#   ./scripts/build.sh --run        # Build then start the server
#   ./scripts/build.sh --clean      # Wipe build/ then rebuild
#   ./scripts/build.sh --help       # Print this help text
# =============================================================================

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
BUILD_TYPE="Release"
RUN_AFTER_BUILD=false
CLEAN_BUILD=false

# ── Argument parsing ──────────────────────────────────────────────────────────
for arg in "$@"; do
  case "$arg" in
    --debug)  BUILD_TYPE="Debug" ;;
    --run)    RUN_AFTER_BUILD=true ;;
    --clean)  CLEAN_BUILD=true ;;
    --help|-h)
      sed -n '2,12p' "$0" | sed 's/^# //'
      exit 0 ;;
    *) echo "Unknown argument: $arg" >&2; exit 1 ;;
  esac
done

# ── Helpers ───────────────────────────────────────────────────────────────────
log()  { echo -e "\033[1;34m[build]\033[0m $*"; }
ok()   { echo -e "\033[1;32m[  OK ]\033[0m $*"; }
err()  { echo -e "\033[1;31m[FAIL]\033[0m $*" >&2; exit 1; }

# ── Prerequisite checks ───────────────────────────────────────────────────────
for tool in cmake g++ make; do
  command -v "$tool" &>/dev/null || err "$tool not found. Please install it."
done

GCC_VER=$(g++ -dumpversion | cut -d. -f1)
[[ "$GCC_VER" -ge 8 ]] || err "g++ version $GCC_VER is too old. Need GCC ≥ 8 for C++17."

# ── Clean ─────────────────────────────────────────────────────────────────────
if $CLEAN_BUILD && [[ -d "$BUILD_DIR" ]]; then
  log "Cleaning build directory..."
  rm -rf "$BUILD_DIR"
fi

# ── Configure ────────────────────────────────────────────────────────────────
mkdir -p "$BUILD_DIR"
log "Configuring ($BUILD_TYPE)…"
cmake -S "$PROJECT_ROOT" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
  > "$BUILD_DIR/cmake_configure.log" 2>&1 \
  || { cat "$BUILD_DIR/cmake_configure.log"; err "CMake configure failed."; }

# ── Build ─────────────────────────────────────────────────────────────────────
NPROC=$(nproc 2>/dev/null || sysctl -n hw.logicalcpu 2>/dev/null || echo 2)
log "Building with $NPROC jobs…"
cmake --build "$BUILD_DIR" --config "$BUILD_TYPE" -j "$NPROC" \
  || err "Build failed."

BINARY="$BUILD_DIR/fileserver"
[[ -x "$BINARY" ]] || err "Binary not found at $BINARY"

ok "Build succeeded → $BINARY"

# ── Run ───────────────────────────────────────────────────────────────────────
if $RUN_AFTER_BUILD; then
  log "Starting server (cwd: $PROJECT_ROOT)…"
  cd "$PROJECT_ROOT"
  mkdir -p data/uploads
  exec "$BINARY"
fi
