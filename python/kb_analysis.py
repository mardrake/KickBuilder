#!/usr/bin/env python3
"""Analysis helpers for the Kick Builder engine.

Renders every techno style through the kb_cli binary, measures the result and
writes waveform/spectrum plots that make it easy to compare the styles.

Usage:
    python3 kb_analysis.py render --out ../out           # render all styles
    python3 kb_analysis.py render --out ../out --plot    # + PNG plots
    python3 kb_analysis.py analyse --in file.wav         # single file report
"""
import argparse
import json
import math
import struct
import subprocess
import wave
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent


def find_cli() -> Path:
    candidates = [ROOT / "build" / "kb_cli", ROOT / "build" / "kb_cli.exe",
                  ROOT / "build" / "Release" / "kb_cli.exe"]
    for c in candidates:
        if c.exists():
            return c
    raise SystemExit("kb_cli binary not found - build the project first (see docs/BUILD.md)")


def run_cli(args):
    return subprocess.run([str(find_cli()), *args], capture_output=True, text=True, check=True).stdout


def read_wav(path: Path):
    with wave.open(str(path), "rb") as w:
        n, ch, sw, sr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
        raw = w.readframes(n)
    if sw == 3:
        data = []
        for i in range(0, len(raw), 3):
            v = raw[i] | (raw[i + 1] << 8) | (raw[i + 2] << 16)
            if v & 0x800000:
                v -= 1 << 24
            data.append(v / 8388608.0)
        samples = data
    elif sw == 2:
        samples = [s / 32768.0 for s in struct.unpack('<%dh' % (len(raw) // 2), raw)]
    else:
        samples = list(struct.unpack('<%df' % (len(raw) // 4), raw))
    left = samples[0::ch]
    right = samples[1::ch] if ch > 1 else left
    return left, right, sr


def fft_magnitude(signal, size=2048):
    """Small radix-2 FFT returning the magnitudes of one frame."""
    n = size
    a = list(signal[:n]) + [0.0] * max(0, n - len(signal))
    j = 0
    for i in range(1, n):
        bit = n >> 1
        while j & bit:
            j ^= bit
            bit >>= 1
        j |= bit
        if i < j:
            a[i], a[j] = a[j], a[i]
    length = 2
    while length <= n:
        ang = -2.0 * math.pi / length
        wr, wi = math.cos(ang), math.sin(ang)
        for i in range(0, n, length):
            cr, ci = 1.0, 0.0
            for k in range(length // 2):
                ur, ui = a[i + k], a[i + k + length // 2]
                vr = a[i + k + length // 2] * cr - a[i + k + length // 2] * ci
                vi = a[i + k + length // 2] * ci + a[i + k + length // 2] * cr
                a[i + k] = ur + vr
                a[i + k + length // 2] = ur - vr
                cr, ci = cr * wr - ci * wi, cr * wi + ci * wr
        length <<= 1
    return [math.hypot(a[2 * k], a[2 * k + 1]) / n for k in range(n // 2)]


def analyse(path: Path):
    left, right, sr = read_wav(path)
    n = len(left)
    peak = max((abs(v) for v in left), default=0.0)
    rms = math.sqrt(sum(v * v for v in left) / max(1, n))
    m = min(n, int(sr * 0.4))
    best_f, best_mag = 0.0, 0.0
    for f in range(20, 400):
        w = 2.0 * math.pi * f / sr
        re = sum(left[i] * math.cos(w * i) for i in range(m))
        im = sum(left[i] * math.sin(w * i) for i in range(m))
        mag = math.sqrt(re * re + im * im) / max(1, m)
        if mag > best_mag:
            best_mag, best_f = mag, f
    midi = round(69 + 12 * math.log2(best_f / 440.0)) if best_f > 0 else 0
    names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
    return {"file": str(path), "sr": sr, "duration": n / sr, "peak": peak, "rms": rms,
            "body_hz": best_f, "note": f"{names[midi % 12]}{midi // 12 - 1}"}


def plot_styles(out_dir: Path, files):
    try:
        import matplotlib
        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib not available - skipping plots")
        return
    cols = 3
    rows = math.ceil(len(files) / cols)
    fig, axes = plt.subplots(rows, cols, figsize=(4.2 * cols, 3.0 * rows))
    fig.patch.set_facecolor("#14101a")
    axes = axes.ravel() if hasattr(axes, 'ravel') else [axes]
    for ax, (name, path) in zip(axes, files):
        left, right, sr = read_wav(path)
        t = [i / sr for i in range(len(left))]
        ax.set_facecolor("#1e1a28")
        ax.plot(t, left, color="#b14df0", linewidth=0.7)
        ax.set_title(name, color="#e9e5f2", fontsize=9)
        ax.tick_params(colors="#8d8499", labelsize=7)
        for spine in ax.spines.values():
            spine.set_color("#272134")
        ax.grid(color="#272134", linewidth=0.4)
    for ax in axes[len(files):]:
        ax.axis('off')
    fig.tight_layout()
    out = out_dir / "styles_waveforms.png"
    fig.savefig(out, dpi=110, facecolor=fig.get_facecolor())
    print("wrote", out)

    fig, ax = plt.subplots(figsize=(11, 5))
    ax.set_facecolor("#1e1a28")
    fig.patch.set_facecolor("#14101a")
    for name, path in files:
        left, right, sr = read_wav(path)
        mags = fft_magnitude(left)
        freqs = [k * sr / (2 * len(mags)) for k in range(len(mags))]
        ax.plot(freqs, mags, label=name, linewidth=0.9)
    ax.set_xscale('log')
    ax.set_xlim(20, 20000)
    ax.set_yscale('log')
    ax.set_ylim(1e-4, 1)
    ax.set_xlabel("Hz", color="#e9e5f2")
    ax.set_ylabel("magnitude", color="#e9e5f2")
    ax.tick_params(colors="#8d8499")
    ax.grid(color="#272134", linewidth=0.4)
    ax.legend(fontsize=8, ncol=3, facecolor="#1e1a28", labelcolor="#e9e5f2")
    out = out_dir / "styles_spectrum.png"
    fig.tight_layout()
    fig.savefig(out, dpi=110, facecolor=fig.get_facecolor())
    print("wrote", out)


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    r = sub.add_parser('render')
    r.add_argument("--out", default=str(ROOT / "out"))
    r.add_argument("--bpm", type=float, default=132.0)
    r.add_argument("--seed", type=int, default=42)
    r.add_argument("--chaos", type=int, default=0)
    r.add_argument("--plot", action="store_true")
    a = sub.add_parser('analyse')
    a.add_argument("--in", dest="input", required=True)
    a.add_argument("--plot", action="store_true")
    args = ap.parse_args()

    if args.cmd == 'analyse':
        print(json.dumps(analyse(Path(args.input)), indent=2))
        return

    out_dir = Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    report = []
    styles = [l.strip() for l in run_cli(['liststyles']).splitlines() if l.strip()]
    files = []
    for i, style in enumerate(styles):
        safe = style.replace(' ', '_')
        path = out_dir / f"{i:02d}_{safe}.wav"
        run_cli(['render', '--style', str(i), '--bpm', str(args.bpm), '--seed', str(args.seed),
                 '--chaos', str(args.chaos), '--out', str(path)])
        rep = analyse(path)
        report.append(rep)
        files.append((style, path))
        print(f"{style:<14} {rep['duration']:.3f}s  peak {rep['peak']:.3f}  rms {rep['rms']:.4f}  "
              f"body {rep['body_hz']:.0f}Hz  {rep['note']}")
    (out_dir / "report.json").write_text(json.dumps(report, indent=2))
    print("wrote", out_dir / "report.json")
    if args.plot:
        plot_styles(out_dir, files)


if __name__ == "__main__":
    main()