#!/usr/bin/env bash
# Build the Geant4 executable locally on huashan.
# Usage: ./scripts/local_build.sh
set -euo pipefail

source /home/yubx/opt/g4setup/env.sh
ROOT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${CALO_BUILD_DIR:-$(cd "$ROOT_DIR/.." && pwd)/g4build}"

echo "== source: $ROOT_DIR/calo"
echo "== build : $BUILD_DIR"
cmake -S "$ROOT_DIR/calo" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"${CALO_JOBS:-8}"
echo "== built: $BUILD_DIR/calo"
