#!/usr/bin/env bash
# Cross compiles the VST3 plugin for Windows x64 from Linux using mingw-w64.
#
# Requires: apt install g++-mingw-w64-x86-64
#
# NOTE: JUCE 8 unconditionally includes <d2d1_3.h> on Windows, which mingw-w64
# does not ship, so the Windows build uses the JUCE 7.0.12 checkout.
# Point JUCE_PATH at your own checkout to override.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${BUILD_DIR:-${ROOT}/build-win}"
TOOLCHAIN="${BUILD}.toolchain.cmake"

JUCE_PATH="${JUCE_PATH:-/workspace/third_party/JUCE7}"
if [ ! -f "${JUCE_PATH}/CMakeLists.txt" ]; then
  JUCE_PATH="${ROOT}/third_party/JUCE"
fi

cat > "${TOOLCHAIN}" <<'EOF'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(TOOLCHAIN_PREFIX x86_64-w64-mingw32)
set(CMAKE_C_COMPILER   ${TOOLCHAIN_PREFIX}-gcc-posix)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++-posix)
set(CMAKE_RC_COMPILER  ${TOOLCHAIN_PREFIX}-windres)
set(CMAKE_FIND_ROOT_PATH /usr/${TOOLCHAIN_PREFIX})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
# mingw does not pull in <cstring> transitively the way MSVC does, which breaks
# some JUCE headers (juce_RenderingHelpers.h uses memset).
set(KB_MINGW_INCLUDES "-include cstring")
# Link the mingw runtime statically: the VST3 must not depend on
# libwinpthread-1.dll / libgcc_s_seh-1.dll / libstdc++-6.dll.
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
set(CMAKE_MODULE_LINKER_FLAGS_INIT "-static")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "-static")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${KB_MINGW_INCLUDES}")
EOF

cmake -S "${ROOT}" -B "${BUILD}" -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_TOOLCHAIN_FILE="${TOOLCHAIN}" \
      -DCMAKE_CXX_FLAGS="-include cstring -I${ROOT}/tools/mingw_shims" \
      -DJUCE_PATH="${JUCE_PATH}" \
      -DJUCE_USE_DIRECT2D=0 \
      -DCMAKE_EXE_LINKER_FLAGS="-static" \
      -DCMAKE_MODULE_LINKER_FLAGS="-static" \
      -DCMAKE_SHARED_LINKER_FLAGS="-static"
cmake --build "${BUILD}" --config Release -j "$(nproc)"

# The JUCE manifest helper cannot run on the Linux host, so the bundle
# metadata is written by a small Python script instead.
python3 "${ROOT}/tools/make_vst3_manifest.py" \
        "${BUILD}/KickBuilder_artefacts/Release/VST3/Kick Builder.vst3" \
        --juce-root "${JUCE_PATH}"

echo
echo "Windows bundle:"
find "${BUILD}" -maxdepth 4 -name "*.vst3" -print