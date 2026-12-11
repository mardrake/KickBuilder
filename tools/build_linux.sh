#!/usr/bin/env bash
# Builds the VST3 plugin, the standalone app and the tools on Linux.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cmake -S "${ROOT}" -B "${ROOT}/build" -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build "${ROOT}/build" --config Release -j "$(nproc)"
echo
echo "VST3 bundle:"
find "${ROOT}/build" -maxdepth 4 -name "*.vst3" -print