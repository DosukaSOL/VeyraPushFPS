#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Likely7, DosukaSOL and the VeyraPushFPS contributors.
"""VeyraPushFPS's introduction video (1920 x 1080, 30 frames a second, about 50 seconds).

It opens with the Veyra logo and the PushFPS logo, the same size, side by side; both break into pixels
that fly together and become the VeyraPushFPS gamepad (Veyra's pixels on the left, PushFPS's on the
right, PushFPS's chevrons in the middle), and the logo animation of scripts/brand/veyrapushfps_motion.py
writes the wordmark. Then the features, each over a real screenshot of the app, and "available to
download soon". Every scene is cut on the music's bars (a 120 BPM track made for this video; the film
starts at its 8th second, where its two motifs answer each other before they lock into one groove).

  python3 scripts/brand/make_veyrapushfps_video.py --shots <dir> --veyra <veyra-logo.png> \
      --pushfps <pushfps-logo.png> --music <track.mp3> --out <film.mp4>
  python3 scripts/brand/make_veyrapushfps_video.py ... --still 6.2 frame.png    # one moment

The screenshots come from the screenshots workflow (real app, R-* entries); nothing here draws an interface.
The music, the screenshots and the film are not kept in the repository.
"""
from __future__ import annotations

import argparse
import math
import os
import random
import subprocess
import sys
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, str(Path(__file__).resolve().parent))
import veyrapushfps_motion as M  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
W, H, FPS = 1920, 1080, 30
INK, WHITE, LIME = M.INK, M.WHITE, M.LIME
MUSIC_START = 8.0          # seconds into the track where the film starts
TOTAL = 50.0
FONT = ROOT / "website/fonts/InterTight-var.woff"

ARGS = None


def font(size, weight="SemiBold"):
    f = ImageFont.truetype(str(FONT), size)
    f.set_variation_by_name(weight)
    return f


def clamp01(x): return M.clamp01(x)
def at(t, a, b): return M.at(t, a, b)
def ease(x): return M.in_out_cubic(x)
def out(x): return M.out_cubic(x)


# ---------------------------------------------------------------- the two logos and their pixels
EQUAL_AREA = 205000        # each logo covers the same area on screen (equal credit)
GAP = 190


@lru_cache(None)
def source_logos():
    out_ = []
    for path in (ARGS.veyra, ARGS.pushfps):
        im = Image.open(path).convert("RGBA")
        im = im.crop(im.getchannel("A").point(lambda v: 255 if v > 24 else 0).getbbox())
        aspect = im.width / im.height
        w = math.sqrt(EQUAL_AREA * aspect); h = w / aspect
        out_.append((im, w, h))
    total = out_[0][1] + out_[1][1] + GAP
    x0 = (W - total) / 2
    cx = [x0 + out_[0][1] / 2, x0 + out_[0][1] + GAP + out_[1][1] / 2]
    return [(im, w, h, c, 470.0) for (im, w, h), c in zip(out_, cx)]


def logo_place(i, t):
    """Where logo i stands at t (before it breaks into pixels): it drifts towards the middle from 4 s."""
    im, w, h, cx, cy = source_logos()[i]
    d = ease(at(t, 4.0, 5.6))
    cx2 = cx + (W / 2 - cx) * 0.22 * d
    k = (1 - 0.06 * d) * (1 + 0.012 * beat(t) * (1 - d))
    return cx2, cy, w * k, h * k


def beat(t):
    """A short pulse on each beat of the opening (120 BPM)."""
    p = (t % 0.5) / 0.5
    return math.exp(-p * 7)


PITCH = 13.0               # screen pixels between particles


@lru_cache(None)
def particles():
    """Every particle: start (logo i, position at rest), colour, target cell, timing."""
    rnd = random.Random(7)
    srcs = []
    for i in (0, 1):
        im, w, h, _, _ = source_logos()[i]
        cx, cy, ww, hh = logo_place(i, 5.6)
        a = np.array(im).astype(np.float32)
        nx, ny = int(ww / PITCH), int(hh / PITCH)
        for gy in range(ny):
            for gx in range(nx):
                x0 = int(gx * im.width / nx); x1 = max(x0 + 1, int((gx + 1) * im.width / nx))
                y0 = int(gy * im.height / ny); y1 = max(y0 + 1, int((gy + 1) * im.height / ny))
                patch = a[y0:y1, x0:x1]
                al = patch[..., 3].mean() / 255
                if al < 0.45: continue
                wsum = patch[..., 3:4].sum((0, 1)) + 1e-6
                col = tuple(int(v) for v in (patch[..., :3] * patch[..., 3:4]).sum((0, 1)) / wsum)
                sx = cx - ww / 2 + (gx + .5) * ww / nx; sy = cy - hh / 2 + (gy + .5) * hh / ny
                # PushFPS's chevrons (the right end of its logo) fly into the middle of the gamepad.
                chev = i == 1 and (x0 + x1) / 2 > im.width * 0.885
                srcs.append(dict(i=i, x=sx, y=sy, size=ww / nx, col=col, chev=chev))
    cells, chev_box = landing()
    body = [s for s in srcs if not s["chev"]]
    chevs = [s for s in srcs if s["chev"]]
    # Left to right onto left to right: the new gamepad is Veyra's pixels on its left, PushFPS's on its right.
    body.sort(key=lambda s: (s["x"], s["y"]))
    order = sorted(range(len(cells)), key=lambda j: (cells[j][0], cells[j][1]))
    for k, s in enumerate(body):
        j = order[min(len(order) - 1, int(k * len(order) / len(body)))]
        s["tx"], s["ty"], s["tsize"] = cells[j]
        s["tcol"] = WHITE
    pts = chevron_points()
    for k, s in enumerate(chevs):
        s["tx"], s["ty"] = pts[(k * 7919) % len(pts)]; s["tsize"] = 9.0
        s["tcol"] = LIME
    for s in srcs:
        d = math.hypot(s["x"] - W / 2, s["y"] - H / 2)
        s["t0"] = 5.6 + 0.55 * rnd.random() + (0.35 if s["chev"] else 0.0) * (1 - d / 1000)
        s["t1"] = min(7.93, s["t0"] + 1.55 + 0.35 * rnd.random())
        s["arc"] = (rnd.random() - 0.5) * 220
    return srcs


BRAND_AT_LANDING = 1180.0  # the logo animation's clock when the pixels land (the gamepad is whole)


@lru_cache(None)
def landing():
    """The gamepad's cells and the chevrons' box on screen at the landing moment (render()'s layout)."""
    st = M.state(BRAND_AT_LANDING)
    cx0, cy0, cx1, cy1 = M.CONTENT
    s = min(W * 0.78, 1400 * W / 1920) / (cx1 - cx0)
    ox = W / 2 - (cx0 + cx1) / 2 * s; oy = H / 2 - (cy0 + cy1) / 2 * s
    shift = 763.0 * (1 - st["slide"]); z = st["zoom"]
    pcx, pcy = M.PAD_CENTRE
    mx = lambda x: ox + (pcx + shift + (x - pcx) * z) * s
    my = lambda y: oy + (pcy + (y - pcy) * z) * s
    px0, py0, px1, py1 = M.PAD
    cw, ch = (px1 - px0) / M.COLS, (py1 - py0) / M.ROWS
    cells = [(mx(px0 + (c + .5) * cw), my(py0 + (r + .5) * ch), cw * s * z) for (c, r) in M.grid()]
    cimg, (bx, by, bw, bh) = M.chevron()
    left = bx - M.CHEV_SHIFT
    box = (mx(left), my(by), (bw + M.CHEV_SHIFT) * s * z, bh * s * z)
    return cells, box


@lru_cache(None)
def chevron_points():
    """Points inside the two chevrons' lime at the landing moment, for PushFPS's chevron pixels to land on."""
    st = M.state(BRAND_AT_LANDING)
    cx0, cy0, cx1, cy1 = M.CONTENT
    s = min(W * 0.78, 1400 * W / 1920) / (cx1 - cx0)
    ox = W / 2 - (cx0 + cx1) / 2 * s; oy = H / 2 - (cy0 + cy1) / 2 * s
    shift = 763.0 * (1 - st["slide"]); z = st["zoom"]
    pcx, pcy = M.PAD_CENTRE
    cimg, (bx, by, bw, bh) = M.chevron()
    w, h = round(bw * s * z), round(bh * s * z)
    a = np.array(cimg.resize((w, h), Image.LANCZOS)).astype(int)
    lime = (a[..., 1] > 180) & (a[..., 0] < 220) & (a[..., 2] < 150) & (a[..., 3] > 200)
    pts = []
    for dx in (0.0, M.CHEV_SHIFT * st["split"]):
        ccx = ox + (pcx + shift + (bx - M.CHEV_SHIFT + bw / 2 + dx - pcx) * z) * s
        ccy = oy + (pcy + (by + bh / 2 - pcy) * z) * s
        for yy in range(0, h, 5):
            for xx in range(0, w, 5):
                if lime[yy, xx]: pts.append((ccx - w / 2 + xx, ccy - h / 2 + yy))
    return pts


def lerp(a, b, u): return a + (b - a) * u


def draw_particles(img, t):
    d = ImageDraw.Draw(img)
    for p in sorted(particles(), key=lambda q: q["chev"]):   # the chevrons' pixels over the body
        u = ease(at(t, p["t0"], p["t1"]))
        dx, dy = p["tx"] - p["x"], p["ty"] - p["y"]
        L = math.hypot(dx, dy) + 1e-6
        off = math.sin(math.pi * u) * p["arc"]
        x = p["x"] + dx * u - dy / L * off
        y = p["y"] + dy * u + dx / L * off
        size = lerp(p["size"], p["tsize"], u) * (1 - 0.25 * math.sin(math.pi * u))
        cw = clamp01((u - 0.4) / 0.5)
        col = tuple(int(lerp(a, b, cw)) for a, b in zip(p["col"], p["tcol"]))
        h2 = size / 2
        d.rectangle([x - h2, y - h2, x + h2, y + h2], fill=col + (255,))


def glow_spot(img, cx, cy, r, color, alpha):
    if alpha <= 0.01 or r < 4: return
    g = Image.new("L", (int(r * 2), int(r * 2)), 0)
    ImageDraw.Draw(g).ellipse([r * .5, r * .5, r * 1.5, r * 1.5], fill=255)
    g = g.filter(ImageFilter.GaussianBlur(r * .22))
    layer = Image.new("RGBA", g.size, color + (0,)); layer.putalpha(g.point(lambda v: int(v * alpha)))
    img.alpha_composite(layer, (int(cx - r), int(cy - r)))


def text(img, xy, s, size, weight="SemiBold", fill=WHITE, alpha=1.0, anchor="la"):
    if alpha <= 0.01: return
    layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(layer).text(xy, s, font=font(size, weight), fill=fill + (int(255 * alpha),), anchor=anchor)
    img.alpha_composite(layer)


def prelude(t):
    img = Image.new("RGBA", (W, H), INK + (255,))
    if t < 5.95:
        for i in (0, 1):
            im, w, h, _, _ = source_logos()[i]
            cx, cy, ww, hh = logo_place(i, t)
            a = out(at(t, 0.05 + 0.5 * i, 0.6 + 0.5 * i))       # Veyra on the first beat, PushFPS on the second
            gone = at(t, 5.6, 5.95)
            if a <= 0 or gone >= 1: continue
            glow_spot(img, cx, cy, max(ww, hh) * 0.9, WHITE, 0.07 * a * (1 - gone))
            lg = im.resize((max(1, int(ww)), max(1, int(hh))), Image.LANCZOS)
            al = lg.getchannel("A").point(lambda v: int(v * a * (1 - gone)))
            lg.putalpha(al)
            img.alpha_composite(lg, (int(cx - ww / 2), int(cy - hh / 2 + (1 - a) * 18)))
        # The names under them, the same size: Veyra by Likely7, PushFPS by DosukaSOL.
        names = [("Veyra", "Likely7"), ("PushFPS", "DosukaSOL")]
        for i in (0, 1):
            cx, cy, ww, hh = logo_place(i, t)
            a = out(at(t, 0.9 + 0.5 * i, 1.5 + 0.5 * i)) * (1 - at(t, 4.0, 4.6))
            base = 470 + 210 + 40
            text(img, (cx, base), names[i][0], 40, "SemiBold", WHITE, a, "ma")
            text(img, (cx, base + 54), "by " + names[i][1], 30, "Regular", (170, 170, 178), a, "ma")
    if t >= 5.6:
        draw_particles(img, t)
    # The pixels gather: a lime light grows where the chevrons land.
    cells, (bx, by, bw, bh) = landing()
    glow_spot(img, bx + bw / 2, by + bh / 2, 230, LIME, 0.28 * at(t, 7.0, 7.95) ** 3)
    return img


# ---------------------------------------------------------------- the logo, written
def brand(tb, centre=None, scale_mul=1.0, flash=0.0):
    s = min(W * 0.78, 1400 * W / 1920) / (M.CONTENT[2] - M.CONTENT[0]) * scale_mul
    img = M.render(min(tb, M.TIMES["hold"]), (W, H), "dark", background=True, scale=s, centre=centre, away=False)
    if flash > 0:
        # The flash follows the chevrons as the mark moves to its place.
        st = M.state(min(tb, M.TIMES["hold"]))
        cx0, cy0, cx1, cy1 = M.CONTENT
        cx, cy = centre or (W / 2, H / 2)
        ox = cx - (cx0 + cx1) / 2 * s; oy = cy - (cy0 + cy1) / 2 * s
        shift = 763.0 * (1 - st["slide"]); z = st["zoom"]
        pcx, pcy = M.PAD_CENTRE
        _, (bx, by, bw, bh) = M.chevron()
        gx = ox + (pcx + shift + (bx - M.CHEV_SHIFT / 2 + bw / 2 - pcx) * z) * s
        gy = oy + (pcy + (by + bh / 2 - pcy) * z) * s
        glow_spot(img, gx, gy, 380 * z / 1.7, LIME, 0.32 * flash)
    return img


def scene_logo(t):  # 8.0 .. 12.0
    lt = t - 8.0
    tb = BRAND_AT_LANDING + lt * 1000
    up = ease(at(lt, 1.7, 2.3))
    img = brand(tb, centre=(W / 2, H / 2 - 95 * up), scale_mul=1 - 0.12 * up, flash=M.pulse(lt * 1000, -40, 520))
    a1 = out(at(lt, 2.0, 2.5)); a2 = out(at(lt, 2.35, 2.85))
    text(img, (W / 2, 600 + (1 - a1) * 16), "Frame generation, AI picture enhancement and streaming.", 46, "SemiBold", WHITE, a1, "ma")
    text(img, (W / 2, 670 + (1 - a2) * 16), "For consoles, videos and PC games.", 40, "Regular", (178, 178, 186), a2, "ma")
    return img


# ---------------------------------------------------------------- feature scenes over real screenshots
@lru_cache(None)
def shot(name):
    p = Path(ARGS.shots) / f"{name}.png"
    return Image.open(p).convert("RGBA")


@lru_cache(None)
def framed(name, width, crop=None):
    im = shot(name)
    if crop: im = im.crop(crop)
    if im.height * width / im.width > 760: width = int(im.width * 760 / im.height)
    h = int(im.height * width / im.width)
    im = im.resize((width, h), Image.LANCZOS)
    r = 16
    mask = Image.new("L", im.size, 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, width - 1, h - 1], r, fill=255)
    pad = 60
    out_ = Image.new("RGBA", (width + pad * 2, h + pad * 2), (0, 0, 0, 0))
    sh = Image.new("L", out_.size, 0); ImageDraw.Draw(sh).rounded_rectangle([pad, pad + 18, pad + width, pad + h + 18], r, fill=150)
    shadow = Image.new("RGBA", out_.size, (0, 0, 0, 0)); shadow.putalpha(sh.filter(ImageFilter.GaussianBlur(26)))
    out_.alpha_composite(shadow)
    body = Image.new("RGBA", im.size, (0, 0, 0, 0)); body.paste(im, (0, 0), mask)
    out_.alpha_composite(body, (pad, pad))
    ImageDraw.Draw(out_).rounded_rectangle([pad, pad, pad + width - 1, pad + h - 1], r, outline=(46, 46, 52, 255), width=1)
    return out_, pad


@lru_cache(None)
def small_logo():
    p = ROOT / "website/assets/logo-wordmark.png"
    im = Image.open(p).convert("RGBA")
    h = 34
    return im.resize((int(im.width * h / im.height), h), Image.LANCZOS)


def wrap(s, size, weight, width):
    f = font(size, weight)
    words, lines, cur = s.split(), [], ""
    for w_ in words:
        nxt = (cur + " " + w_).strip()
        if f.getlength(nxt) <= width or not cur: cur = nxt
        else: lines.append(cur); cur = w_
    if cur: lines.append(cur)
    return lines


def feature(lt, dur, title, sub, shot_name, side="right", crop=None, tag=None):
    img = Image.new("RGBA", (W, H), INK + (255,))
    # The screenshot: slides in, then drifts slowly.
    width = 1080
    fr, pad = framed(shot_name, width, crop)
    a = out(at(lt, 0.0, 0.45))
    k = 1.0 + 0.025 * (lt / dur)
    fw, fh = int(fr.width * k), int(fr.height * k)
    frk = fr.resize((fw, fh), Image.LANCZOS) if k != 1 else fr
    room = W - 60 - 720                      # the screenshot's half of the frame
    fx = (W - 60 - (fw - pad) - max(0, (room - (fw - 2 * pad)) // 2)) if side == "right" else (60 - pad + max(0, (room - (fw - 2 * pad)) // 2))
    fy = (H - fh) // 2 + 30
    fx += int((1 - a) * (70 if side == "right" else -70))
    if a < 1:
        frk = frk.copy(); frk.putalpha(frk.getchannel("A").point(lambda v: int(v * a)))
    img.alpha_composite(frk, (fx, fy))
    # The words, centred on the screenshot's height.
    col_w = 560
    tx = 110 if side == "right" else W - 110 - col_w
    tlines = wrap(title, 60, "SemiBold", col_w - 34)
    slines = wrap(sub, 32, "Regular", col_w - 34)
    block = len(tlines) * 72 + 24 + len(slines) * 46 + (60 if tag else 0)
    ty = H // 2 + 30 - block // 2 + (60 if tag else 0)
    a1 = out(at(lt, 0.15, 0.6)); a2 = out(at(lt, 0.35, 0.8))
    if tag:
        ta = out(at(lt, 0.05, 0.4))
        d = ImageDraw.Draw(img)
        tw = font(26, "SemiBold").getlength(tag)
        d.rounded_rectangle([tx + 34, ty - 62, tx + 34 + tw + 32, ty - 20], 8, fill=LIME + (int(255 * ta),))
        text(img, (tx + 50, ty - 41), tag, 26, "SemiBold", INK, ta, "lm")
    # A lime pixel before the title: the logo's own square.
    ImageDraw.Draw(img).rectangle([tx, ty + 16, tx + 14, ty + 30], fill=LIME + (int(255 * a1),))
    y = ty
    for ln in tlines:
        text(img, (tx + 34, y + (1 - a1) * 14), ln, 60, "SemiBold", WHITE, a1)
        y += 72
    y += 24
    for ln in slines:
        text(img, (tx + 34, y + (1 - a2) * 14), ln, 32, "Regular", (178, 178, 186), a2)
        y += 46
    lg = small_logo(); la = out(at(lt, 0.2, 0.7)) * 0.9
    l2 = lg.copy(); l2.putalpha(lg.getchannel("A").point(lambda v: int(v * la)))
    img.alpha_composite(l2, (tx + 34, 96) if side == "right" else (W - 110 - lg.width, 96))
    return img


def words_scene(lt, lines, sub=None):
    img = Image.new("RGBA", (W, H), INK + (255,))
    y = 430 - 40 * (len(lines) - 1)
    for i, ln in enumerate(lines):
        a = out(at(lt, 0.1 + 0.25 * i, 0.6 + 0.25 * i))
        text(img, (W / 2, y + (1 - a) * 16), ln, 72, "SemiBold", WHITE, a, "ma")
        y += 92
    if sub:
        a = out(at(lt, 0.7, 1.2))
        text(img, (W / 2, y + 30 + (1 - a) * 14), sub, 36, "Regular", (178, 178, 186), a, "ma")
    return img


def finale(lt):
    img = brand(M.TIMES["hold"], centre=(W / 2, H / 2 - 70), scale_mul=0.9)
    a = out(at(lt, 0.5, 1.1))
    text(img, (W / 2, 640 + (1 - a) * 14), "Available to download soon.", 48, "SemiBold", WHITE, a, "ma")
    fade = at(lt, 5.3, 6.0)
    if fade > 0:
        img = Image.blend(img, Image.new("RGBA", (W, H), INK + (255,)), fade)
    return img


# Scenes: (start, end, function of local time). Every start is on a bar of the music (2 s at 120 BPM).
SCENES = [
    (0.0, 8.0, lambda lt: prelude(lt)),
    (8.0, 12.0, lambda lt: scene_logo(8.0 + lt)),
    (12.0, 16.0, lambda lt: feature(lt, 4, "One app. The best of Veyra and PushFPS.",
                                   "Quick setup, presets and every tool in one place.", "home")),
    (16.0, 20.0, lambda lt: feature(lt, 4, "Every console, one window.",
                                   "Capture cards, PS5 Remote Play, Xbox and Moonlight.", "sources", side="left")),
    (20.0, 24.0, lambda lt: feature(lt, 4, "A sharper, cleaner picture.",
                                   "AI picture enhancement, upscaling and HDR, live.", "pro")),
    (24.0, 28.0, lambda lt: feature(lt, 4, "PC games, built in.",
                                   "Native mode adds frame generation and HDR to single-player PC games.", "native",
                                   side="left", tag="New", crop=(205, 20, 1440, 430))),
    (28.0, 32.0, lambda lt: feature(lt, 4, "Every frame generation method.",
                                   "NVIDIA, AMD FSR, Intel XeSS, ANR by Apex Compute and PushFlow.", "framegen")),
    (32.0, 36.0, lambda lt: feature(lt, 4, "Made for playing.",
                                   "Crosshair Hold, Subtitle Hold, mouse and keyboard for PS5, Check my setup.", "hud",
                                   side="left", crop=(480, 50, 1440, 880))),
    (36.0, 40.0, lambda lt: feature(lt, 4, "Record, stream, compare.",
                                   "Instant replay, going live and before-and-after clips.", "live")),
    (40.0, 44.0, lambda lt: words_scene(lt, ["Made together by", "Likely7 and DosukaSOL."],
                                        "The best of Veyra and PushFPS, in one app.")),
    (44.0, TOTAL, lambda lt: finale(lt)),
]


def frame_at(t):
    for a, b, f in SCENES:
        if a <= t < b or (b == TOTAL and t >= a):
            return f(t - a).convert("RGB")
    raise ValueError(t)


def render_scene(k, out_dir):
    a, b, f = SCENES[k]
    path = out_dir / f"scene{k:02d}.mp4"
    tmp = out_dir / f"scene{k:02d}.part.mp4"
    n = int(round((b - a) * FPS))
    p = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
                          "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-preset", "veryfast", "-crf", "17",
                          "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(tmp)], stdin=subprocess.PIPE)
    for i in range(n):
        p.stdin.write(f(i / FPS).convert("RGB").tobytes())
    p.stdin.close()
    if p.wait() == 0:
        os.replace(tmp, path)
    return path


def main():
    global ARGS
    ap = argparse.ArgumentParser()
    ap.add_argument("--shots", required=True)
    ap.add_argument("--veyra", required=True)
    ap.add_argument("--pushfps", required=True)
    ap.add_argument("--music")
    ap.add_argument("--out", default="veyrapushfps-intro.mp4")
    ap.add_argument("--still", nargs=2)
    ap.add_argument("--scenes", help="comma-separated scene numbers to render again")
    ARGS = ap.parse_args()
    if ARGS.still:
        frame_at(float(ARGS.still[0])).save(ARGS.still[1]); return
    out_dir = Path(ARGS.out).with_suffix("").parent / "scenes"; out_dir.mkdir(parents=True, exist_ok=True)
    todo = [int(x) for x in ARGS.scenes.split(",")] if ARGS.scenes else range(len(SCENES))
    for k in todo:
        print("scene", k, render_scene(k, out_dir), flush=True)
    lst = out_dir / "list.txt"
    lst.write_text("".join(f"file 'scene{k:02d}.mp4'\n" for k in range(len(SCENES))))
    silent = out_dir / "silent.mp4"
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", str(lst), "-c", "copy", str(silent)], check=True)
    if ARGS.music:
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", str(silent), "-ss", str(MUSIC_START), "-i", ARGS.music,
                        "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k",
                        "-af", f"volume=-1.5dB,afade=t=in:st=0:d=0.25,afade=t=out:st={TOTAL - 1.6}:d=1.6",
                        "-t", str(TOTAL), "-movflags", "+faststart", ARGS.out], check=True)
    print("done", ARGS.out)


if __name__ == "__main__":
    main()
