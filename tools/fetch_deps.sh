#!/usr/bin/env bash
# Fetches the third party sources needed to build the plugin.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
THIRD="${ROOT}/third_party"
mkdir -p "${THIRD}"

if [ ! -d "${THIRD}/JUCE" ]; then
    echo "== cloning JUCE 8.0.4"
    git clone --depth 1 --branch 8.0.4 https://github.com/juce-framework/JUCE.git "${THIRD}/JUCE"
fi

# JUCE 8 unconditionally includes <d2d1_3.h> on Windows and mingw-w64 does not
# ship that header, so the mingw cross build uses the 7.0.12 release.
if [ ! -d "${THIRD}/JUCE7" ]; then
    echo "== cloning JUCE 7.0.12 (for the mingw cross build)"
    git clone --depth 1 --branch 7.0.12 https://github.com/juce-framework/JUCE.git "${THIRD}/JUCE7"
fi

echo "== dependencies ready in ${THIRD}"