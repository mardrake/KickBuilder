# Kick Builder (open source)

Techno kick generator plugin (VST3) inspired by the commercial *Teknovault Kick Builder*.
Style driven randomisation, six stacked kick parts, a nine module FX rack, beat synced
length, key detection, auto gain and a live visualiser.

[![License: AGPL-3.0](https://img.shields.io/badge/licence-AGPL--3.0-7419ea)](LICENSE)
[![VST3](https://img.shields.io/badge/VST3-Windows%20x64-38d39f)](docs/BUILD.md)
[![JUCE](https://img.shields.io/badge/JUCE-7%20%2F%208-b14df0)](docs/BUILD.md)

![Kick Builder interface](docs/images/gui.svg)

> A detailed breakdown of the original plugin and the promo video - including a
> feature-by-feature comparison - is in [docs/ANALYSIS.md](docs/ANALYSIS.md).

## What it does

* **9 techno sub-genres with their own rules** - Free Build, Rumble, Reverse Bass, Industrial,
  Psy, Schranz, Rumble Clean, Newstyle, Rawstyle. Every style defines which kick parts are
  active, the tuning/decay/click/drive ranges and the default FX chain.
* **6 kick part slots** - SUB, PUNCH, CRUNCH, RUMBLE, TOP, ENHANCER. Each slot has its own
  volume, pitch, stretch, mute, solo and lock switch, and can be replaced with your own WAV.
* **Randomise with rules** - locked parts stay, solo/mute survive the roll.
* **Chaos layers** - up to four extra rolls on top, with pitch, stretch, FX chain and preset
  randomisation.
* **9 FX modules, freely reorderable** - Distortion, Equalizer, Mid/Side EQ, Kick Shaper,
  Transient Shaper, Finalizer, Multiband, Filters, Convolver. Each module has its own mix,
  presets, on/off and can be moved up/down in the chain.
* **Visualiser** - SUM (dry), POST (after the rack), CLIP (with clip indicator), FULL/MID/SIDE
  stereo views plus a draggable frequency band (ALL / SUB / BODY / NO SUB).
* **Key detection** - the fundamental of the rendered kick is detected and shown as a note.
* **Auto gain** - every roll lands at 0 dBFS.
* **Beat handling** - kick length of 1 beat or full sample, BPM stretch, keep pitch or repitch,
  tempo follow, and an align blend that pulls the part transients together.

## Try it on Windows (no build needed)

The prebuilt package is stored **in this repository**, so anybody can grab it and
test it straight away:

```bash
git clone https://github.com/mardrake/KickBuilder.git
cd KickBuilder
python3 tools/unpack_windows_build.py
```

```powershell
git clone https://github.com/mardrake/KickBuilder.git
cd KickBuilder
powershell -ExecutionPolicy Bypass -File tools\unpack_windows_build.ps1
```

That writes `dist/KickBuilder-Windows-x64.zip` - the VST3 bundle (`Kick Builder.vst3`),
the standalone application and the README. Unzip it, copy `Kick Builder.vst3` into
`C:\Program Files\Common Files\VST3\` and rescan the plug-ins in the DAW.

Why base64? The GitHub contents API only accepts text, so the ZIP is kept as 31 chunks
in [`dist/windows-x64/`](dist/windows-x64). The SHA-256 of the decoded ZIP is listed in
`dist/windows-x64/SHA256SUMS.txt`:

```
fdfeb1a91bdf3c0975bd2d087a623b4afcf1368a7704a0ec8eec9902406955f4  KickBuilder-Windows-x64.zip
```

The binaries are built with the JUCE 7 release, because JUCE 8 needs a Windows SDK
header that mingw-w64 does not ship. The same package is attached to the Releases page
of this repository.

## Build

```bash
git clone <this repo> && cd kickbuilder
tools/fetch_deps.sh          # clones JUCE 8.0.4 into third_party/
tools/build_linux.sh         # or tools/build_windows.sh
```

See [docs/BUILD.md](docs/BUILD.md) for Windows, macOS and Linux instructions, including
cross compilation from Linux.

## Install

* **Windows**: copy `Kick Builder.vst3` to `C:\Program Files\Common Files\VST3\`
  and rescan the plug-ins. The binary has no external dependencies - it only imports
  system DLLs.
* **Linux**: copy `Kick Builder.vst3` to `~/.vst3/`

The plugin is a MIDI synth: plug it into a track, hit a key and you get the current kick.
Press **ROLL** in the GUI to generate a new one.

Windows is the platform the released binaries are built and tested on. Linux and macOS
builds are possible from source (see [docs/BUILD.md](docs/BUILD.md)).

### Diagnostics in the interface

The second row of the header shows what the plugin sees, which makes problems easy
to localise: `MIDI n` counts the note-ons that arrived from the host, `48.0k 512 2ch`
shows the sample rate, the block size and the channel count the host passes in, and
`OUT` is the peak level of the last output block.

## Command line tool

`kb_cli` renders the engine without a DAW:

```bash
kb_cli styles                       # list the techno styles
kb_cli render --style 3 --out k.wav # render one kick
kb_cli demo --out ./out             # render one kick per style
kb_cli analyse --in k.wav           # peak / rms / body frequency / note
```

## Python analysis

```bash
python3 python/kb_analysis.py render --out out --plot
```

renders every style, measures it and writes waveform/spectrum plots plus `report.json`.

## Tests

```bash
g++ -O2 -std=c++17 -o kb_test tools/kb_test.cpp core/*.cpp && ./kb_test
```

checks the phase vocoder (pitch/length/level), all nine styles, auto gain and key detection.

```bash
cmake --build build --target kb_plugin_test
./build/kb_plugin_test_artefacts/Release/kb_plugin_test \
    "build/KickBuilder_artefacts/Release/VST3/Kick Builder.vst3"
```

renders a kick through the plugin processor, prints the parameter values and checks that the
built bundle exports a valid VST3 factory.

## Documentation

* [docs/ANALYSIS.md](docs/ANALYSIS.md) - analysis of the original Teknovault plugin and video
* [docs/BUILD.md](docs/BUILD.md) - build instructions for Windows, macOS and Linux

## Layout

```
core/     portable C++17 DSP engine (no JUCE, no dependencies)
plugin/   JUCE processor + full GUI
standalone/ standalone application
tools/    CLI, tests, build scripts
python/   analysis helpers
docs/     analysis of the original plugin, build notes
```

## Licence

**AGPLv3** - the licence of the JUCE framework this plugin is built on. JUCE is dual
licensed (AGPLv3 for open source use or a commercial JUCE licence), so a public build
of this plugin has to be distributed under AGPLv3 as well.

The DSP core in `core/` is plain C++17 without any JUCE dependency and carries no
restriction from the framework, so it can be reused in other projects under the
terms you like.

Prebuilt binaries of this repository are released under the same AGPLv3 terms, with
the corresponding source code.
