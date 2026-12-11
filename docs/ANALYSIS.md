# Analysis: Teknovault *Kick Builder* and the promo video

Sources: the product page `teknovault.com/products/plugin_techno_kickbuilder` (Shopify product
JSON, including the full feature list) and the video **"The Best Techno Plugin EVER Released?
Build Infinite Kicks"** by Teknovault (`youtube.com/watch?v=At5g4UvT_Fc`).

The page and the video describe the same product: the video is the official demo of the plugin
whose marketing copy is on the store page.

## Product model

The original is not a synth with a waveform display - it is a **kick part arranger**:

1. The kick is split into named roles: **PUNCH**, **CRUNCH**, **RUMBLE**, **TOP/TRANSIENT**,
   **ENHANCER (TAIL+)** and a sub layer. The header of every slot names its role.
2. Every slot holds a sample from a library of **2300+ handmade kick parts** (no generative AI),
   navigable per folder, with `Browse file...` to drop in your own samples.
3. **Generate > Randomize** rolls a fresh kick *following the rules of the current style*.
   Locked parts stay, and a part's solo/mute survives the roll.
4. **CHAOS** adds up to four extra rolls on top of the samples, each with pitch (-3..+3
   semitones), stretch, a chain from the FX chain library and a preset in every FX module.
5. The **visualiser** can show the kick *before* the rack (SUM), *after* the rack (POST), as it
   would be exported (CLIP), or only one stereo channel (FULL / MID / SIDE), plus a frequency
   band view (ALL / SUB / BODY / NO SUB) with two draggable dots.
6. **9 FX modules** in a reorderable rack: Distortion, Equalizer, Mid/Side EQ, Kick Shaper,
   Transient Shaper, Finalizer, Multiband, Filters, Convolver. Each module has its own MIX,
   its own output meter and its own preset list.
7. Global settings: kick length (1 beat / full sample), BPM stretch, stretch mode (keep pitch /
   repitch), play on roll, auto gain, tempo (manual / follow DAW), key detection sensitivity,
   key track octave, align blend.

## Sound design of the nine FX modules (as described by the vendor)

| # | Module | What the text says |
|---|--------|--------------------|
| 01 | Distortion | Soft Clip, Hard Clip, Waveshaper, Asymmetric Waveshaper (draw your own curve), Wavefolding, Rectify, more. Drive, 0 dBFS ceiling, live waveform response. |
| 02 | Equalizer | Up to 12 bands: bells, low/high shelves, low/high cuts, notches. Q, gain, frequency, type a frequency or snap it to a note between C0 and B9. |
| 03 | Mid/Side EQ | Same band toolbox applied to the mid and side signals. |
| 04 | Kick Shaper | Bass boost low shelf, bass mono below a set frequency, and a clipper that shows in real time which part of the waveform got clipped. |
| 05 | Transient Shaper | Attack / hold / decay shaping of the transient. |
| 06 | Finalizer | The final stage: bass boost, bass mono, clipper. |
| 07 | Multiband | Upward **and** downward compression per band with DEPTH and TIME, crossover frequencies for high/mid/bass and per band gain. |
| 08 | Filters | Phaser, comb, notch, low-pass, high-pass, band-pass, dB slope modes, polarity switch. |
| 09 | Convolver | Convolution on top of the kick with an envelope synced to the beat. |

## Techno sub-genres

The page names the styles it ships: **Industrial, Schranz, Reverse Bass, Newstyle, Rumble, Clean
Rumble, Zaag** (it claims 9 sub-genres in 9 styles, the list above names 7 - the remaining two
are not published). Our implementation ships nine and documents the rules of each.

## Feature parity

| Original | This implementation |
|----------|--------------------|
| 2300+ handmade kick parts | Procedurally generated part library (9 styles x 6 roles, deterministic seeds) - a different, infinitely repeatable library |
| 9 sub-genre styles with rules | 9 styles with explicit rules (which slots are active, tune/decay/click/drive ranges) |
| Randomize, locked parts, solo/mute survive | Implemented |
| CHAOS: up to 4 extra rolls, pitch/stretch/FX chain/preset | Implemented (pitch +/-3 semitones, stretch, per module preset randomisation) |
| 9 FX modules, reorder, duplicate, power, remove, per module MIX + presets + meter | 9 modules, reorder (up/down), on/off, per module MIX and presets; meter replaced by the CLIP visualiser indicator |
| Draw your own waveshaper curve | 7 saturation modes with drive/asymmetry/bias (no freehand curve editor) |
| 12 EQ bands | 8 EQ bands + 4 Mid/Side bands, type/frequency/gain/Q |
| Convolver with beat synced envelope | 8 procedural rooms + user IR slot, beat synced envelope |
| Visualiser SUM/POST/CLIP/FULL/MID/SIDE + frequency band | Implemented, with draggable band handles |
| Key detection + key track octave | Key detection implemented (autocorrelation on the rendered kick); octave shift is a parameter |
| Auto gain to 0 dBFS | Implemented |
| Kick length 1 beat / full, BPM stretch, keep pitch / repitch | Implemented |
| Align blend | Implemented (onset alignment of the parts) |
| Drag and drop your samples | Per slot `...` button opens a file browser (WAV) |
| Mac AU / VST3 | VST3 (Windows/macOS/Linux) |

## Differences that matter

* The original sells **handmade samples**; this project **synthesises** the parts. The result is
  a different (and endless) library, but it is not the same 2300 samples.
* The original's per module **meter** and **duplicate/remove** buttons are not reproduced; the
  chain is reordered with up/down arrows and the clipping is shown in the visualiser.
* There is no freehand waveshaper drawing; the distortion module offers seven modes instead.
* There is no AU build and no product unlocking.

## What the video frame shows (UI breakdown)

The promo frame of *Build Infinite Kicks* shows the KICK page of the plugin. Everything below is
read literally off that frame:

**Header bar** - `TEKNOVAULT` logo, two main tabs (`KICK` active, `FX`), a power button, a big
`RANDOMIZE ALL` button, a preset selector (`< Init RUMBLE KICKS >`), `Save`, a `♪ MELODIC`
toggle (key following) and a `Library` button.

**Style bar** - nine genre buttons: `FREE BUILD`, `RUMBLE`, `REVERSE BASS`, `INDUSTRIAL`, `PSY`,
`SCHRANZ`, `RUMBLE CLEAN`, `NEWSTYLE`, `RAWSTYLE`. This is the authoritative list of the nine
sub-genres; the store page text only names seven of them (and mentions `Zaag` instead of
`PSY`/`RAWSTYLE`), so the two sources disagree slightly - our implementation follows the video.

**Transport row** - play / loop / stop, a `150 BPM` readout, a `KEY G2` selector, then `RANDOMIZE`,
`EMPTY BUILDER`, `KEEP FADES` and `COPY -> FREE BUILD`.

**Visualiser** - a multi trace oscilloscope over a 1/16 grid. White = the summed master (`SUM`),
red/orange = the punch body, mint = the transient, cyan = the rumble tail. View modes in the
top right corner: `PARTS`, `SUM`, `POST`, `CLIP`.

**Layer strips at the bottom** - each layer is a channel strip with a sample browser (`< Punch
Techno 1 >`), a mini waveform preview, three knobs (`VOL`, `PITCH`, `STRETCH`) and a button row
(`RANDOMIZE`, lock, `M`, `S`, `P`). Layers are colour coded: punch = coral, transient = mint,
rumble = cyan.

**Colour scheme** - matte black/charcoal, lime green as the active-state accent, per layer
colours for the traces.

### Consequences for this implementation

* The nine styles are named exactly as in the video.
* The layer strips are modelled as the six part slots (SUB / PUNCH / CRUNCH / RUMBLE / TOP /
  ENHANCER) with the same VOL / PITCH / STRETCH knobs, per slot randomise, lock, mute, solo.
* The visualiser reproduces SUM / POST / CLIP and adds the frequency band view.
* `MELODIC` (key following) corresponds to our key detection + key track octave.
* Not reproduced: the `PARTS` view (separate per layer traces), the transport row of the standalone
  app, `KEEP FADES`, `EMPTY BUILDER`, `COPY -> FREE BUILD` and the preset library browser.
