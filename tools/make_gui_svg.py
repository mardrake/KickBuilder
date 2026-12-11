#!/usr/bin/env python3
"""Generate docs/images/gui.svg - a vector rendering of the Kick Builder GUI.

The repository preview image is produced as SVG so that it stays a small,
diff friendly text file that renders on GitHub without any binary assets.
Run:  python3 tools/make_gui_svg.py > docs/images/gui.svg
"""

BG       = "#14101a"
PANEL    = "#1e1a28"
PANEL_ALT= "#272134"
ACCENT   = "#7419ea"
ACCENT2  = "#b14df0"
TEXT     = "#e9e5f2"
DIM      = "#8d8499"
GOOD     = "#38d39f"
WARN     = "#ff5c72"
FONT     = "'DejaVu Sans','Segoe UI',Arial,Helvetica,sans-serif"
MONO     = "'DejaVu Sans Mono','Consolas',monospace"

W, H = 1400, 900
out = []


def add(s):
    out.append(s)


def esc(t):
    return (t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))


def rect(x, y, w, h, fill, r=0, stroke=None, sw=1.0, opacity=None):
    s = '<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s"' % (x, y, w, h, fill)
    if r:
        s += ' rx="%.1f" ry="%.1f"' % (r, r)
    if opacity is not None:
        s += ' fill-opacity="%.3f"' % opacity
    if stroke:
        s += ' stroke="%s" stroke-width="%.1f"' % (stroke, sw)
    s += '/>'
    add(s)


def text(x, y, t, size=11, fill=TEXT, weight="normal", anchor="start", family=FONT, ls=None):
    s = '<text x="%.1f" y="%.1f" font-family="%s" font-size="%s" fill="%s"' % (
        x, y, family, size, fill)
    if weight != "normal":
        s += ' font-weight="%s"' % weight
    if anchor != "start":
        s += ' text-anchor="%s"' % anchor
    if ls is not None:
        s += ' letter-spacing="%.1f"' % ls
    s += ">%s</text>" % esc(t)
    add(s)


def label(x, y, w, h, t, size=11, fill=TEXT, weight="normal", anchor="start", family=FONT):
    text(x + (w / 2 if anchor == "middle" else 0), y + h / 2 + size * 0.36, t, size, fill, weight, anchor, family)


def button(x, y, w, h, t, fill=PANEL_ALT, tfill=TEXT, size=11, radius=4, weight="normal"):
    rect(x, y, w, h, fill, r=radius)
    label(x, y, w, h, t, size, tfill, weight, anchor="middle")


def toggle(x, y, w, h, t, on=False, size=11):
    fill = ACCENT if on else PANEL_ALT
    tfill = BG if on else DIM
    rect(x, y, w, h, fill, r=4)
    rect(x + 5, y + h / 2 - 6, 12, 12, BG if on else "#3a3348", r=3)
    text(x + 22, y + h / 2 + size * 0.36, t, size, tfill)


def slider(x, y, w, h, value=0.5, label_text=None, label_w=54, thumb=8, vertical=False, size=10):
    """Horizontal slider with an optional label on the left, JUCE style."""
    if label_text is not None:
        text(x, y + h / 2 + size * 0.36, label_text, size, DIM)
        x += label_w
        w -= label_w
    track_y = y + h / 2 - 3
    rect(x, track_y, w, 6, PANEL_ALT, r=3)
    if value > 0:
        rect(x, track_y, max(2.0, w * value), 6, ACCENT, r=3)
    tx = x + w * value
    rect(tx - thumb / 2, track_y - (thumb - 6) / 2, thumb, thumb, TEXT, r=2)


def knob(x, y, d, value=0.5, caption=None, value_text=None, color=ACCENT, size=9):
    """Rotary knob: track ring, filled arc, thumb line, caption below."""
    cx, cy = x + d / 2, y + d / 2
    r = d / 2 - 3
    add('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="none" stroke="%s" stroke-width="4"/>' % (cx, cy, r, PANEL_ALT))
    import math
    a0 = math.radians(135)
    a1 = math.radians(135 + 270 * value)
    x0, y0 = cx + r * math.cos(a0), cy + r * math.sin(a0)
    x1, y1 = cx + r * math.cos(a1), cy + r * math.sin(a1)
    large = 1 if (a1 - a0) > math.pi else 0
    add('<path d="M %.2f %.2f A %.2f %.2f 0 %d 1 %.2f %.2f" fill="none" stroke="%s" stroke-width="4" stroke-linecap="round"/>'
        % (x0, y0, r, r, large, x1, y1, color))
    ang = a1
    lx, ly = cx + (r - 10) * math.cos(ang), cy + (r - 10) * math.sin(ang)
    add('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="3" stroke-linecap="round"/>'
        % (cx, cy, lx, ly, TEXT))
    if caption:
        text(cx, y + d + 11, caption, size, DIM, anchor="middle")
    if value_text:
        text(cx, y + d + 22, value_text, 9, TEXT, anchor="middle", family=MONO)


def combo(x, y, w, h, value, size=11):
    rect(x, y, w, h, PANEL_ALT, r=4)
    text(x + 9, y + h / 2 + size * 0.36, value, size, TEXT)
    ax = x + w - 18
    ay = y + h / 2
    add('<path d="M %.1f %.1f L %.1f %.1f L %.1f %.1f" fill="none" stroke="%s" stroke-width="2" stroke-linecap="round"/>'
        % (ax - 5, ay - 2, ax, ay + 3, ax + 5, ay - 2, ACCENT2))


# ---------------------------------------------------------------- document
add('<?xml version="1.0" encoding="UTF-8"?>')
add('<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (W, H, W, H))
add('<rect width="%d" height="%d" fill="%s"/>' % (W, H, BG))
add('<rect x="0" y="0" width="%d" height="1" fill="%s" fill-opacity="0.5"/>' % (W, PANEL_ALT))

# ---------------------------------------------------------------- header row 1
text(4, 30, "KICK BUILDER", 22, ACCENT2, "bold", ls=1.0)
text(210, 28, "techno kick generator", 12, DIM)
combo(356, 6, 144, 26, "Industrial")
button(506, 6, 89, 26, "ROLL", ACCENT, "#ffffff", 11, 4, "bold")
text(600, 30, "KEY Fm", 15, GOOD, "bold")

knob(908, 2, 34, 0.35, "Chaos  0 layers", None, size=9)
knob(1010, 2, 34, 0.72, "BPM  138", None, size=9)
toggle(1104, 10, 104, 24, "FOLLOW DAW")
knob(1218, 2, 34, 0.6, "Master  0.0 dB", None, size=9)
toggle(1300, 10, 96, 24, "AUTO GAIN")

# ---------------------------------------------------------------- header row 2
combo(2, 50, 116, 26, "1 Beat")
combo(126, 50, 102, 26, "Keep Pitch")
toggle(238, 56, 112, 24, "BPM STRETCH")
slider(360, 54, 98, 18, 0.5, "Align")
slider(462, 54, 98, 18, 0.85, "Key Detect")

# diagnostics (right aligned, second row of the header)
text(1390, 66, "48.0k  512  2ch", 9, DIM, anchor="end")
rect(1176, 61, 10, 10, GOOD, r=5)
text(1192, 70, "MIDI 12", 9, DIM)
rect(960, 61, 170, 10, PANEL, r=3)
rect(960, 61, 118, 10, GOOD, r=3)
text(1136, 70, "OUT", 9, DIM)

# ---------------------------------------------------------------- kick part cards
PARTS = [
    ("SUB", "sub_deep_104", 0.82, 0.3, 0.6),
    ("PUNCH", "punch_body_221", 0.74, 0.5, 0.4),
    ("CRUNCH", "crunch_noise_88", 0.45, 0.8, 0.25),
    ("RUMBLE", "rumble_low_57", 0.9, 0.2, 0.7),
    ("TOP", "top_click_310", 0.38, 0.9, 0.15),
    ("ENHANCER", "enh_airy_402", 0.28, 1.0, 0.1),
]
pw = W / 6.0
for i, (role, name, vol, pitch, stretch) in enumerate(PARTS):
    cx = i * pw + 4
    cy = 116
    cw = pw - 8
    ch = 230
    rect(cx, cy, cw, ch, PANEL, r=6)
    rect(cx, cy, cw, 26, PANEL_ALT, r=6)
    rect(cx, cy + 20, cw, 6, PANEL_ALT)
    text(cx + 10, cy + 18, role, 12, ACCENT2, "bold", ls=0.6)
    text(cx + cw - 10, cy + 18, "ON", 10, GOOD, anchor="end")
    knob(cx + 14, cy + 38, 46, vol, None, None)
    text(cx + 14, cy + 105, name[:12], 8, DIM, family=MONO)
    slider(cx + 74, cy + 40, cw - 86, 18, vol, "VOL", 40, size=9)
    slider(cx + 74, cy + 64, cw - 86, 18, pitch, "PITCH", 40, size=9)
    slider(cx + 74, cy + 88, cw - 86, 18, stretch, "STRETCH", 48, size=9)
    bw = (cw - 24) / 4.0
    for j, bt in enumerate(("M", "S", "L", "FILE")):
        button(cx + 6 + j * bw, cy + 118, bw - 4, 24, bt, PANEL_ALT, TEXT, 10, 4)
    # level bars
    for k in range(3):
        rect(cx + 8 + k * 26, cy + 150, 22, 6, PANEL_ALT, r=3)
        rect(cx + 8 + k * 26, cy + 150, 22 * (0.35 + 0.2 * k), 6, ACCENT if k else GOOD, r=3)
    slider(cx + 8, cy + 162, cw - 16, 18, 0.42, "TONE", 44)
    slider(cx + 8, cy + 184, cw - 16, 18, 0.28, "DECAY", 44)

# ---------------------------------------------------------------- visualiser
vy = 356
rect(4, vy, W - 8, 300, PANEL, r=6)
row = vy + 4
for i, t in enumerate(("SUM", "POST", "CLIP", "FULL", "MID", "SIDE")):
    button(8 + i * 58, row, 54, 22, t, ACCENT if i == 0 else PANEL_ALT, BG if i == 0 else TEXT, 10, 3)
for i, t in enumerate(("ALL", "SUB", "BODY", "NO SUB")):
    button(8 + 348 + i * 72, row, 68, 22, t, ACCENT if i == 0 else PANEL_ALT, BG if i == 0 else TEXT, 10, 3)

# waveform panel
wx, wy, ww, wh = 10, vy + 32, 700, 262
rect(wx, wy, ww, wh, BG, r=4)
for i in range(1, 8):
    x = wx + ww * i / 8.0
    add('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1" stroke-opacity="0.25"/>'
        % (x, wy, x, wy + wh, PANEL_ALT))
for i in range(1, 4):
    y = wy + wh * i / 4.0
    add('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1" stroke-opacity="0.25"/>'
        % (wx, y, wx + ww, y, PANEL_ALT))
cy0 = wy + wh / 2
add('<line x1="%.1f" y1="%.1f" x2="%.1f" y2="%.1f" stroke="%s" stroke-width="1" stroke-opacity="0.6"/>'
    % (wx, cy0, wx + ww, cy0, PANEL_ALT))
# decaying kick waveform
import math
pts = []
n = 300
for i in range(n + 1):
    t = i / float(n)
    env = math.exp(-3.4 * t)
    wave = math.sin(2 * math.pi * (2.2 * t + 7.5 * t * t))
    pts.append((wx + ww * t, cy0 - env * (58 + 46 * t) * wave))
d = "M %.2f %.2f " % pts[0]
for p in pts[1:]:
    d += "L %.2f %.2f " % p
add('<path d="%s" fill="none" stroke="%s" stroke-width="2" stroke-linejoin="round" stroke-opacity="0.95"/>' % (d, ACCENT2))
add('<path d="%s" fill="none" stroke="%s" stroke-width="1" stroke-opacity="0.35"/>' % (d, ACCENT))
text(wx + 8, wy + 18, "kick waveform", 10, DIM)

# spectrum bars
sx, sy, sw, sh = 720, vy + 32, 660, 262
rect(sx, sy, sw, sh, BG, r=4)
bars = 64
for i in range(bars):
    t = i / float(bars - 1)
    f = math.exp(-2.6 * t) * (0.55 + 0.45 * math.sin(i * 1.7) ** 2)
    h = max(3.0, f * (sh - 30))
    rect(sx + 8 + i * (sw - 16) / bars, sy + sh - 10 - h, (sw - 16) / bars - 2, h, ACCENT, r=1)
text(sx + 8, sy + 18, "spectrum", 10, DIM)

# ---------------------------------------------------------------- fx rack
fy = 664
rect(2, fy, W - 4, 232, PANEL, r=6)
FX = [
    ("Distortion", [("Drive", 0.55), ("Tone", 0.4), ("Mix", 0.3)], "Crush"),
    ("Equalizer", [("Low", 0.3), ("Mid", 0.5), ("High", 0.62)], "Scoop"),
    ("Mid/Side EQ", [("Width", 0.5), ("Mid F", 0.4), ("Gain", 0.2)], "Wide"),
    ("Kick Shaper", [("Drive", 0.7), ("Tight", 0.45), ("Clip", 0.12)], "Punch"),
    ("Transient Shaper", [("Attack", 0.3), ("Body", 0.55), ("Mix", 0.4)], "Snap"),
]
for i, (title, rows, preset) in enumerate(FX):
    x = 8 + i * 268
    w = 258
    rect(x, fy + 6, w, 220, PANEL_ALT, r=6)
    rect(x, fy + 6, w, 24, "#1f1a2c", r=6)
    rect(x, fy + 24, w, 6, "#1f1a2c")
    text(x + 10, fy + 23, title, 11, TEXT, "bold")
    rect(x + w - 34, fy + 10, 20, 16, ACCENT, r=3)
    text(x + w - 24, fy + 22, "P", 9, BG, "bold", anchor="middle")
    text(x + w - 78, fy + 22, "\u25b2", 8, DIM, anchor="middle")
    text(x + w - 58, fy + 22, "\u25bc", 8, DIM, anchor="middle")
    slider(x + 10, fy + 38, w - 20, 18, 0.75, "MIX", 34)
    y = fy + 62
    for (rl, rv) in rows:
        slider(x + 10, y, w - 20, 18, rv, rl, 54)
        y += 26
    text(x + 10, fy + 150, "preset", 9, DIM)
    combo(x + 10, fy + 156, w - 90, 22, preset, 10)
    knob(x + 12, fy + 186, 44, 0.5, None, None)
    knob(x + 66, fy + 186, 44, 0.35, None, None)
    knob(x + 120, fy + 186, 44, 0.6, None, None)
    for k in range(8):
        rect(x + 172 + k * 10, fy + 196, 6, 24, PANEL, r=2)
        rect(x + 172 + k * 10, fy + 196 + 24 * (1 - (0.25 + 0.09 * k) % 1.0), 6, 24 * (0.25 + 0.09 * k) % 1.0, GOOD, r=2)
text(W - 14, fy + 228, "9 modules", 9, DIM, anchor="end")

add('</svg>')

svg = "\n".join(out) + "\n"
open("/workspace/kickbuilder/docs/images/gui.svg", "w").write(svg)
print("bytes", len(svg))
