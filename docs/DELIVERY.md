# Kick Builder - open source techno kick generator (VST3)

An open source re-implementation of the commercial *Teknovault Kick Builder* plugin.
JUCE based, AGPLv3 licensed (the licence of the JUCE framework).

![GUI](images/gui.png)

## Contents

| Path | Contents |
|------|----------|
| `KickBuilder-Windows-x64/Kick Builder.vst3` | the Windows plugin, ready to install |
| `KickBuilder-Windows-x64/Standalone/Kick Builder.exe` | the same plugin without a DAW, for testing |
| `kickbuilder-source.zip` | the complete source tree |
| `images/gui.png` | screenshot of the interface |

## Installing

Copy the whole `Kick Builder.vst3` folder into

```
C:\Program Files\Common Files\VST3\
```

and rescan the plug-ins in your DAW. The binary has no external dependencies: it only
imports system DLLs, so nothing else has to be copied next to it.

## How to play it

Kick Builder is an **instrument**, not a sampler: it plays a generated techno kick.

1. Put the channel on a track and send MIDI into it. In FL Studio the channel rack
   step of the Kick Builder channel does that - click the steps you want to use
   (by default they are all off, which is why nothing is heard).
2. Press play. Every note plays the kick once from the beginning.
3. Press **ROLL** to generate a new kick that follows the rules of the selected style.
4. The six part cards (SUB / PUNCH / CRUNCH / RUMBLE / TOP / ENHANCER) are the layers
   of the kick: **ON** switches a layer on, the three knobs are volume (dB), pitch
   (semitones) and stretch (ratio), **M** mutes, **S** solos, **L** locks the part so
   that it survives a roll, and **...** loads your own WAV into that layer.
5. The rack at the bottom holds the nine FX modules. Every card has an on/off switch,
   a preset, a mix slider and its own parameters; **UP** / **DN** reorder the chain.
6. The visualiser shows the kick before the rack (SUM), after the rack (POST), the
   clipped signal (CLIP) or the stereo channels (FULL / MID / SIDE), plus the
   frequency band views ALL / SUB / BODY / NO SUB.
7. **Chaos** adds up to four extra rolls on top of the kick.

## Checking that it works

The second row of the header shows what the plugin sees, so it is easy to find out
where a problem is:

| Indicator | Meaning |
|---|---|
| `MIDI n` | number of note-ons that arrived from the host. If it stays at 0 while the pattern plays, the host is not sending notes to this instance |
| `48.0k 512 2ch` | sample rate, block size and the number of channels the host passes into the plugin |
| `OUT` | peak level of the last output block. If it moves, the plugin generates audio |

`KickBuilder-Windows-x64/Standalone/Kick Builder.exe` is the same sound engine
without a DAW: it plays the kick on every note of the MIDI keyboard. If the
standalone makes a sound but the VST3 does not, the problem is in the routing of
the DAW, not in the sound generation.

### If FL Studio stays silent

1. **Only one copy of the plugin.** Delete old versions from
   `C:\Program Files\Common Files\VST3\`, `C:\Program Files (x86)\Common Files\VST3\`
   and from your own plug-in folder, then copy the new bundle into
   `C:\Program Files\Common Files\VST3\` and rescan the plug-ins.
2. **The channel has to be routed.** In the channel rack the Kick Builder channel
   must be routed to the insert (small arrow under the channel) and the little LED
   next to it must be green, otherwise the channel is muted.
3. **Watch the MIDI counter** while the pattern plays. It has to grow - otherwise
   the DAW does not send any note to the plugin.
4. **Watch the OUT meter** while pressing **ROLL**. If it moves but the mixer
   shows no level on the insert, the DAW is not taking the audio from that
   instance (a second instance of the plugin in the channel rack is the usual
   cause: the rack instance is the one that is played, the one in the mixer is
   only an effect slot).

## Building from source

```bash
unzip kickbuilder-source.zip -d kickbuilder && cd kickbuilder
tools/fetch_deps.sh        # clones JUCE 8.0.4 (and 7.0.12 for the Windows cross build)
tools/build_linux.sh      # -> build/KickBuilder_artefacts/Release/VST3/Kick Builder.vst3
tools/build_windows.sh    # cross compile for Windows with mingw-w64
```

See `docs/BUILD.md` for the details and `docs/ANALYSIS.md` for the comparison with the
original plugin and the breakdown of the promo video.

## The build inside the repository

The prebuilt Windows package is committed to this repository as base64 chunks in
`dist/windows-x64/part-XX.b64` (the GitHub contents API only accepts text).
`tools/unpack_windows_build.py` and `tools/unpack_windows_build.ps1` join the chunks,
decode them and verify the result:

```bash
python3 tools/unpack_windows_build.py
```

```
fdfeb1a91bdf3c0975bd2d087a623b4afcf1368a7704a0ec8eec9902406955f4  KickBuilder-Windows-x64.zip
```

The archive contains `Kick Builder.vst3` (the VST3 bundle), `Standalone/Kick Builder.exe`
and the README. The same archive is attached to the GitHub release of this repository.
