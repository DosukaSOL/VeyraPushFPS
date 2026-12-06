#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Likely7, DosukaSOL and the VeyraPushFPS contributors.
"""VeyraPushFPS's logo animation, drawn from the brand files in assets/brand.

The logo is a pixel gamepad with two lime chevrons in its middle and the wordmark "Veyra PushFPS".
The animation tells what the app does: one chevron appears, a second one slides out of it (one frame
becomes two), the gamepad builds outwards from them in rectangular rings of pixels, the mark moves to
its place and a lime scan line writes the wordmark. About 2.2 seconds, then a short letting go.

One timeline, three places:
  * the app's startup animation (qml/Veyra/VeyraPushFpsIntro.qml repeats the numbers in TIMES and the
    positions in LAYOUT: change both together; this script writes the layers that file draws);
  * the animated logo of the README (assets/veyrapushfps-logo-animated-{dark,light}.png);
  * the short logo intro of every VeyraPushFPS video (import render() from here).

  python3 scripts/brand/veyrapushfps_motion.py            # app layers and README animations
  python3 scripts/brand/veyrapushfps_motion.py --frame 1500 out.png   # one moment, for checking
"""
from __future__ import annotations

import math
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[2]
LOGO = ROOT / "assets/brand/veyrapushfps-logo.png"   # horizontal logo, 2216 x 518, the coordinate system used here
MARK = ROOT / "assets/brand/veyrapushfps-mark.png"   # the chevrons at a larger size (transparent)

INK = (13, 13, 15)        # #0D0D0F
WHITE = (255, 255, 255)
LIME = (163, 240, 58)     # #A3F03A

# The pixel gamepad of the logo: 27 x 17 cells between these edges (logo units).
PAD = (120.0, 120.0, 561.0, 397.0)
COLS, ROWS = 27, 17
GRID = [
    "....#####.........#####....",
    "....#####.........#####....",
    "...........................",
    "..#######################..",
    ".#########################.",
    "###########################",
    "####..###############..####",
    "####..###############..####",
    "##......###########..##..##",
    "##......###########..##..##",
    "####..###############..####",
    "####..###############..####",
    "###########################",
    "##########.......##########",
    "#########.........#########",
    ".#######...........#######.",
    "..#####.............#####..",
]
BANDS = 9
ZOOM = 0.7                 # the mark is 1.7 x its size until it moves to its place
PAD_CENTRE = (340.5, 258.5)
CHEV_SHIFT = 35.0          # logo units between the two chevrons
CONTENT = (120.0, 120.0, 2088.0, 397.0)   # the whole logo's ink

# Milliseconds. The QML intro has the same numbers.
TIMES = dict(chev=80, chevLen=360, split=360, splitLen=300, pad=560, bandStep=50, bandLen=220,
             slide=1080, slideLen=480, word=1470, wordLen=520, hold=2150, total=2550)


def clamp01(x): return 0.0 if x < 0 else 1.0 if x > 1 else x
def at(t, a, b): return clamp01((t - a) / (b - a))
def out_cubic(x): return 1 - (1 - x) ** 3
def out_expo(x): return 1.0 if x >= 1 else 1 - 2 ** (-10 * x)
def in_out_sine(x): return (1 - math.cos(math.pi * x)) / 2
def in_out_cubic(x): return 4 * x ** 3 if x < 0.5 else 1 - (-2 * x + 2) ** 3 / 2
def out_back(x, k=1.6): return 1 + (k + 1) * (x - 1) ** 3 + k * (x - 1) ** 2
def pulse(t, a, b):
    p = (t - a) / (b - a)
    if p <= 0 or p >= 1: return 0.0
    return out_cubic(p / 0.2) if p < 0.2 else (1 - (p - 0.2) / 0.8) ** 2


@lru_cache(None)
def grid():
    """The body cells of the gamepad, read from the logo itself (the GRID above is what it gives)."""
    im = np.array(Image.open(LOGO).convert("RGB")).astype(int)
    x0, y0, x1, y1 = PAD
    cells = []
    for r in range(ROWS):
        for c in range(COLS):
            cx = int(x0 + (x1 - x0) * (c + .5) / COLS); cy = int(y0 + (y1 - y0) * (r + .5) / ROWS)
            p = im[cy, cx]
            chevron_zone = 284 <= cx <= 397 and 210 <= cy <= 323
            if p.min() > 128 or chevron_zone:
                cells.append((c, r))
    return cells


def band_of(c, r):
    # Rectangular rings around the chevrons: frames growing outwards.
    d = max(abs(c + .5 - 13.2) / 13.7, abs(r + .5 - 8.5) / 8.5)
    return min(BANDS - 1, int(d * BANDS))


@lru_cache(None)
def chevron():
    """One chevron with its outline, cut from the mark, and where the right one stands in the logo."""
    from scipy import ndimage
    mark = np.array(Image.open(MARK).convert("RGBA")).astype(np.float32)
    lime = (mark[..., 1] > 200) & (mark[..., 0] < 210) & (mark[..., 2] < 140) & (mark[..., 3] > 128)
    lab, n = ndimage.label(lime)
    assert n >= 2, "two chevrons expected in the mark"
    xs = [np.where(lab == i)[1].mean() for i in range(1, n + 1)]
    right = lab == (int(np.argmax(xs)) + 1)
    dist = ndimage.distance_transform_edt(~right)
    keep = np.clip(11.5 - dist, 0, 1)
    out = mark.copy(); out[..., 3] *= keep
    ys, xs2 = np.where(out[..., 3] > 1)
    mx0, mx1, my0, my1 = xs2.min(), xs2.max() + 1, ys.min(), ys.max() + 1
    img = Image.fromarray(out[my0:my1, mx0:mx1].astype(np.uint8), "RGBA")
    # Map the mark's right chevron onto the logo's right chevron by their lime boxes.
    ry, rx = np.where(right)
    logo = np.array(Image.open(LOGO).convert("RGB")).astype(int)
    llime = (logo[..., 1] > 200) & (logo[..., 0] < 210) & (logo[..., 2] < 140)
    llab, ln = ndimage.label(llime)
    lxs = [np.where(llab == i)[1].mean() for i in range(1, ln + 1)]
    lr = llab == (int(np.argmax(lxs)) + 1)
    ly, lx = np.where(lr)
    k = (ly.max() - ly.min() + 1) / (ry.max() - ry.min() + 1)
    box = (lx.min() + (mx0 - rx.min()) * k, ly.min() + (my0 - ry.min()) * k, (mx1 - mx0) * k, (my1 - my0) * k)
    return img, box   # box: x, y, w, h of the RIGHT chevron in logo units; the left one is CHEV_SHIFT to its left


@lru_cache(None)
def wordmark():
    """The wordmark as an alpha mask (white text on the logo's near-black), and its box in logo units."""
    logo = np.array(Image.open(LOGO).convert("RGB")).astype(np.float32)
    x0, y0, x1, y1 = 638, 175, 2096, 384
    a = np.clip((logo[y0:y1, x0:x1].min(axis=2) - 14) / (255 - 14), 0, 1)
    return Image.fromarray((a * 255).astype(np.uint8), "L"), (x0, y0, x1 - x0, y1 - y0)


def state(t):
    """Every value of the animation at t milliseconds (the QML intro computes the same)."""
    T = TIMES
    s = {}
    s["chevOn"] = out_expo(at(t, T["chev"], T["chev"] + T["chevLen"]))
    s["chevAlpha"] = at(t, T["chev"], T["chev"] + 120)
    s["split"] = out_back(at(t, T["split"], T["split"] + T["splitLen"])) if t > T["split"] else 0.0
    s["glow"] = pulse(t, T["split"], T["split"] + 560)
    s["bands"] = [out_cubic(at(t, T["pad"] + b * T["bandStep"], T["pad"] + b * T["bandStep"] + T["bandLen"])) for b in range(BANDS)]
    s["slide"] = in_out_cubic(at(t, T["slide"], T["slide"] + T["slideLen"]))
    s["sweep"] = in_out_sine(at(t, T["word"], T["word"] + T["wordLen"]))
    s["bar"] = at(t, T["word"], T["word"] + 60) * (1 - at(t, T["word"] + T["wordLen"], T["word"] + T["wordLen"] + 140))
    s["zoom"] = 1 + ZOOM * (1 - s["slide"])      # the mark starts larger and settles while it moves
    s["away"] = in_out_sine(at(t, T["hold"], T["total"]))
    return s


def render(t, size, theme="dark", background=True, scale=None, centre=None, away=True):
    """The animation at t ms as an RGBA picture of `size`. theme dark = white logo, light = ink logo."""
    W, H = size
    st = state(t)
    fg = WHITE if theme == "dark" else INK
    cx0, cy0, cx1, cy1 = CONTENT
    s = scale or (min(W * 0.78, 1400 * W / 1920) / (cx1 - cx0))
    cx, cy = centre or (W / 2, H / 2)
    if away:
        s *= 1 + 0.05 * st["away"]
    ox = cx - (cx0 + cx1) / 2 * s
    oy = cy - (cy0 + cy1) / 2 * s
    img = Image.new("RGBA", (W, H), INK + (255,) if background else (0, 0, 0, 0))
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    shift = 763.0 * (1 - st["slide"])
    z = st["zoom"]
    pcx, pcy = PAD_CENTRE
    def mx(x): return ox + (pcx + shift + (x - pcx) * z) * s     # a point of the mark, in pixels
    def my(y): return oy + (pcy + (y - pcy) * z) * s
    px0, py0, px1, py1 = PAD
    cw, ch = (px1 - px0) / COLS, (py1 - py0) / ROWS
    ccx, ccy = px0 + 13.7 * cw, py0 + 8.5 * ch     # the rings' centre (logo units, inside the mark)
    for (c, r) in grid():
        e = st["bands"][band_of(c, r)]
        if e <= 0: continue
        k = 0.9 + 0.1 * e
        x0 = ccx + (px0 + c * cw - ccx) * k; x1 = ccx + (px0 + (c + 1) * cw - ccx) * k
        y0 = ccy + (py0 + r * ch - ccy) * k; y1 = ccy + (py0 + (r + 1) * ch - ccy) * k
        X0, X1 = round(mx(x0)), round(mx(x1)); Y0, Y1 = round(my(y0)), round(my(y1))
        if X1 > X0 and Y1 > Y0:
            d.rectangle([X0, Y0, X1 - 1, Y1 - 1], fill=fg + (round(255 * min(1.0, e * 2.5)),))
    img.alpha_composite(layer)
    # The glow behind the chevrons when the second slides out.
    cimg, (bx, by, bw, bh) = chevron()
    if st["glow"] > 0.01:
        gr = int(bh * s * z * 1.6)
        if gr > 4:
            g = Image.new("L", (gr * 2, gr * 2), 0)
            ImageDraw.Draw(g).ellipse([gr * .55, gr * .55, gr * 1.45, gr * 1.45], fill=255)
            g = g.filter(ImageFilter.GaussianBlur(gr * .2))
            glow = Image.new("RGBA", g.size, LIME + (0,)); glow.putalpha(g.point(lambda v: int(v * 0.42 * st["glow"])))
            gx = mx(bx - CHEV_SHIFT / 2 + bw / 2); gy = my(by + bh / 2)
            img.alpha_composite(glow, (int(gx - gr), int(gy - gr)))
    if st["chevAlpha"] > 0:
        k = (0.55 + 0.45 * st["chevOn"]) * z
        w, h = max(1, round(bw * s * k)), max(1, round(bh * s * k))
        cim = cimg.resize((w, h), Image.LANCZOS)
        if st["chevAlpha"] < 1:
            a = cim.getchannel("A").point(lambda v: int(v * st["chevAlpha"])); cim.putalpha(a)
        left_cx = bx - CHEV_SHIFT + bw / 2
        for dx in (0.0, CHEV_SHIFT * st["split"]):
            ccx2 = mx(left_cx + dx); ccy2 = my(by + bh / 2)
            img.alpha_composite(cim, (round(ccx2 - w / 2), round(ccy2 - h / 2)))
    # The wordmark, written by the scan line.
    wm, (wx, wy, ww, wh) = wordmark()
    if st["sweep"] > 0:
        barw = 0.45 * cw
        barx = wx + (ww + barw * 2) * st["sweep"] - barw
        W2, H2 = max(1, round(ww * s)), max(1, round(wh * s))
        m = wm.resize((W2, H2), Image.LANCZOS)
        cut = int(round((barx - wx) * s))
        if cut < W2:
            mm = np.array(m); mm[:, max(0, cut):] = 0; m = Image.fromarray(mm)
        txt = Image.new("RGBA", m.size, fg + (0,)); txt.putalpha(m)
        img.alpha_composite(txt, (round(ox + wx * s), round(oy + wy * s)))
        if st["bar"] > 0.01:
            bh2 = wh * 1.2 * s; byy = oy + (wy + wh / 2) * s - bh2 / 2
            trail = int(3.2 * cw * s)
            if trail > 1:
                grad = np.linspace(0, 1, trail) ** 2 * 0.38 * st["bar"]
                tr = Image.new("RGBA", (trail, max(1, int(bh2))), LIME + (0,))
                tr.putalpha(Image.fromarray((np.tile(grad, (max(1, int(bh2)), 1)) * 255).astype(np.uint8)))
                img.alpha_composite(tr, (int(ox + barx * s) - trail, int(byy)))
            bar = Image.new("RGBA", (max(1, round(barw * s)), max(1, int(bh2))), LIME + (round(255 * st["bar"]),))
            img.alpha_composite(bar, (int(ox + barx * s), int(byy)))
    if away and st["away"] > 0:
        a = 1 - st["away"]
        logo_only = img if not background else None
        if background:
            ink = Image.new("RGBA", (W, H), INK + (255,))
            img = Image.blend(ink, img, a)
            img.putalpha(img.getchannel("A").point(lambda v: int(v * a)))
        else:
            img.putalpha(img.getchannel("A").point(lambda v: int(v * a)))
    return img


QS = 1.5   # the app's layers are drawn at 1.5 x logo units


def write_app_layers():
    out = ROOT / "qml/Veyra"
    px0, py0, px1, py1 = PAD
    cw, ch = (px1 - px0) / COLS, (py1 - py0) / ROWS
    W, H = math.ceil((px1 - px0) * QS), math.ceil((py1 - py0) * QS)
    for b in range(BANDS):
        im = Image.new("RGBA", (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        for (c, r) in grid():
            if band_of(c, r) != b: continue
            d.rectangle([round(c * cw * QS), round(r * ch * QS), round((c + 1) * cw * QS) - 1, round((r + 1) * ch * QS) - 1], fill=WHITE + (255,))
        im.save(out / f"veyrapushfps-intro-band-{b}.png", optimize=True)
    cimg, (bx, by, bw, bh) = chevron()
    cimg.resize((round(bw * 3), round(bh * 3)), Image.LANCZOS).save(out / "veyrapushfps-intro-chevron.png", optimize=True)
    wm, (wx, wy, ww, wh) = wordmark()
    m = wm.resize((round(ww * QS), round(wh * QS)), Image.LANCZOS)
    txt = Image.new("RGBA", m.size, WHITE + (0,)); txt.putalpha(m); txt.save(out / "veyrapushfps-intro-word.png", optimize=True)
    g = Image.new("L", (256, 256), 0); ImageDraw.Draw(g).ellipse([64, 64, 192, 192], fill=255)
    g = g.filter(ImageFilter.GaussianBlur(34))
    glow = Image.new("RGBA", g.size, LIME + (0,)); glow.putalpha(g); glow.save(out / "veyrapushfps-intro-glow.png", optimize=True)
    print("layers written; QML constants:")
    print(f"  chevron (right) x={bx:.2f} y={by:.2f} w={bw:.2f} h={bh:.2f}")
    print(f"  word x={wx} y={wy} w={ww} h={wh}")
    print("  band cells:", [sum(1 for (c, r) in grid() if band_of(c, r) == b) for b in range(BANDS)])


def write_readme_animations(fps=30):
    end = TIMES["hold"]
    times = [round(i * 1000 / fps) for i in range(int(end * fps / 1000) + 1)] + [end]
    for theme in ("dark", "light"):
        frames = [render(t, (1200, 300), theme, background=False, away=False) for t in times]
        final = render(end, (1200, 300), theme, background=False, away=False)
        durations = [1000 // fps] * len(frames)
        durations[-1] = 4000
        path = ROOT / f"assets/veyrapushfps-logo-animated-{theme}.png"
        # The default image (shown where animated PNG is not supported) is the finished logo; it is not
        # part of the animation, which plays once and stays on the logo.
        final.save(path, save_all=True, append_images=frames, default_image=True, duration=[4000] + durations,
                   loop=1, disposal=1, blend=0, optimize=True)
        print(path.relative_to(ROOT), len(frames), "frames", path.stat().st_size // 1024, "KB")


if __name__ == "__main__":
    if len(sys.argv) >= 3 and sys.argv[1] == "--frame":
        render(float(sys.argv[2]), (1920, 1080)).save(sys.argv[3] if len(sys.argv) > 3 else "frame.png")
    else:
        cells = set(grid())
        assert ["".join("#" if (c, r) in cells else "." for c in range(COLS)) for r in range(ROWS)] == GRID, "the logo's gamepad changed"
        write_app_layers()
        write_readme_animations()
