# Building

## Requirements

* CMake 3.22+, Ninja (optional), a C++17 compiler
* JUCE 8.0.4 - fetched automatically by `tools/fetch_deps.sh`
* JUCE 7.0.12 - also fetched, but only needed for the mingw cross build (see below)
* Linux only: `libasound2-dev libfreetype6-dev libx11-dev libxcomposite-dev libxcursor-dev
  libxrandr-dev libxinerama-dev libgl1-mesa-dev`
* Windows cross build from Linux: `g++-mingw-w64-x86-64`

## Linux

```bash
tools/fetch_deps.sh
tools/build_linux.sh
# -> build/KickBuilder_artefacts/Release/VST3/Kick\ Builder.vst3
```

## Windows

Native (Visual Studio 2022, CMake):

```bat
tools\fetch_deps.sh
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Cross compile from Linux with mingw-w64:

```bash
sudo apt install g++-mingw-w64-x86-64
tools/build_windows.sh
# -> build-win/KickBuilder_artefacts/Release/VST3/Kick\ Builder.vst3
```

Two details make the cross build work:

* **JUCE 7.0.12 instead of JUCE 8.** JUCE 8 includes `<d2d1_3.h>` unconditionally on
  Windows and mingw-w64 does not ship that header, so the cross build points
  `JUCE_PATH` at `third_party/JUCE7`.
* **The runtime is linked statically** (`-static`). Otherwise the plugin depends on
  `libwinpthread-1.dll`, `libgcc_s_seh-1.dll` and `libstdc++-6.dll`, which most DAWs
  do not look for next to the plugin bundle. Check the result with
  `x86_64-w64-mingw32-objdump -p "Kick Builder.vst3" | grep 'DLL Name'` - only
  system DLLs should be listed.

JUCE cannot run its Windows bundle helper on the Linux host, so the
`Contents/Resources/moduleinfo.json` is written by `tools/make_vst3_manifest.py`
(the build script calls it for you).

Copy `Kick Builder.vst3` to `C:\Program Files\Common Files\VST3\`.

## macOS

```bash
tools/fetch_deps.sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j$(sysctl -n hw.ncpu)
```

Then sign and notarise the bundle with your own Apple developer certificate:

```bash
codesign --force --deep --sign "Developer ID Application: YOUR NAME" "build/Kick Builder.vst3"
codesign --verify --deep --strict --verbose=2 "build/Kick Builder.vst3"
xcrun notarytool submit "build/Kick Builder.vst3" --keychain-profile YOUR_PROFILE --wait
xcrun stapler staple "build/Kick Builder.vst3"
```

## Tests and tools

```bash
# engine self test (no JUCE needed)
g++ -O2 -std=c++17 -o kb_test tools/kb_test.cpp core/*.cpp && ./kb_test

# CLI renderer
cmake --build build --target kb_cli && ./build/kb_cli styles

# render a kick through the plugin processor and check the built binary
cmake --build build --target kb_plugin_test
./build/kb_plugin_test_artefacts/Release/kb_plugin_test \
    "build/KickBuilder_artefacts/Release/VST3/Kick Builder.vst3"

# screenshot of the GUI (no display server needed)
./build/KickBuilderStandalone_artefacts/Release/Kick\ Builder --headless --screenshot gui.png

# the same with a real window (needs an X server)
Xvfb :99 -screen 0 1600x1000x24 &
DISPLAY=:99 ./build/KickBuilderStandalone_artefacts/Release/Kick\ Builder --screenshot gui.png
```

## Project layout

| Path | Contents |
|------|----------|
| `core/` | portable C++17 DSP engine, no JUCE dependency |
| `plugin/` | JUCE processor and the full editor |
| `standalone/` | standalone application |
| `tools/` | CLI, tests, build scripts |
| `python/` | analysis helpers |