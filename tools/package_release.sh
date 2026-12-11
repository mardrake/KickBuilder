#!/usr/bin/env bash
# Collects the release artefacts into a single deliver folder:
#   KickBuilder-Windows-x64/Kick Builder.vst3   - the Windows plugin (VST3)
#   kickbuilder-source.zip                       - the full source tree
#   images/                                      - the GUI screenshot
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:-/workspace/deliver}"
WIN_BUILD="${WIN_BUILD:-${ROOT}/build-win7}"

rm -rf "${OUT}"
mkdir -p "${OUT}/KickBuilder-Windows-x64" "${OUT}/images"

echo "== copying the Windows VST3 bundle"
cp -r "${WIN_BUILD}/KickBuilder_artefacts/Release/VST3/Kick Builder.vst3" "${OUT}/KickBuilder-Windows-x64/"

echo "== copying the standalone app (to test the sound without a DAW)"
mkdir -p "${OUT}/KickBuilder-Windows-x64/Standalone"
cp "${WIN_BUILD}/KickBuilderStandalone_artefacts/Release/Kick Builder.exe" \
   "${OUT}/KickBuilder-Windows-x64/Standalone/Kick Builder.exe"

echo "== copying the readme"
cp "${ROOT}/docs/DELIVERY.md" "${OUT}/README.md"

echo "== copying the images"
cp "${ROOT}/docs/images/gui.png" "${OUT}/images/"

echo "== zipping the sources"
python3 - "${ROOT}" "${OUT}/kickbuilder-source.zip" <<'PY'
import os, sys, zipfile
root, dest = sys.argv[1], sys.argv[2]
items = ['CMakeLists.txt', 'LICENSE', 'README.md', 'core', 'plugin', 'standalone', 'tools', 'python', 'docs']
skip_dirs = {'build', '__pycache__', '.git'}
with zipfile.ZipFile(dest, 'w', zipfile.ZIP_DEFLATED) as z:
    for item in items:
        path = os.path.join(root, item)
        if os.path.isfile(path):
            z.write(path, item)
            continue
        for base, dirs, files in os.walk(path):
            dirs[:] = sorted(d for d in dirs if d not in skip_dirs)
            for f in sorted(files):
                if f.endswith(('.o', '.obj', '.pyc')):
                    continue
                full = os.path.join(base, f)
                z.write(full, os.path.relpath(full, root))
print('source zip:', dest, os.path.getsize(dest), 'bytes')
PY

echo
echo "== deliver folder"
find "${OUT}" -type f | sort | sed 's|^|   |'
du -sh "${OUT}"