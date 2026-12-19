#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Host tests of glassine_ui.penstyle (the person's pen ink on the page, shell spec 023): the eink.conf globals
read as the panel daemon reads them, the daemon's numbers (the widths, the taper, charcoal's mask), the strokes
a canvas draws against what the daemon's engine draws (the figures below are from GlassineOS/epd's
epd-penstyle-test), and that painting only reads the points."""
import copy
import math
import os
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "python"))

import cairo  # noqa: E402
from glassine_ui import penstyle as P  # noqa: E402

fails = 0


def ok(cond, what):
    global fails
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails += 1


def near(a, b, e):
    return abs(a - b) <= e


# ---- the file ---------------------------------------------------------------------------------
ok(P.parse("") is None and P.parse("* mode=auto\n@dither=on\n") is None, "no @pen= line: no style (the app draws as before)")
ok(P.parse("# @pen=brush\n") is None, "a comment is not a global")
ok(P.parse("pen=brush\n") is None, "only the lines that start with @ are globals")
s = P.parse("@pen=calligraphy pen_width=1.2 pen_nib=25 pen_angle=30\n")
ok(s.kind == "calligraphy" and near(s.width, 1.2, 1e-9) and near(s.nib, 0.25, 1e-9) and near(s.angle, 30, 1e-9), "values")
s = P.parse("@pen=brush\n@pen_width=99\n@pen_soft=-5\n@pen_density=5\n@pen_nib=1\n@pen_angle=720\n")
ok(s.width == 3.0 and s.soft == 0 and near(s.density, 0.2, 1e-9) and near(s.nib, 0.1, 1e-9) and s.angle == 180, "clamped like the daemon")
ok(P.parse("@pen=charcoal\n@pen_density=500\n").density == 1.0, "density 100 % at most")
s = P.parse("@pen=pen pen=brush\n@pen_width=abc @pen_width=2\n")
ok(s.kind == "brush" and s.width == 2.0, "the last one wins; a word that is no number is ignored")
ok(P.parse("@pen=chisel\n") is None, "an unknown kind names nothing")
ok(P.parse("@pen=brush\n@pen=default\n") is None, "default = off")
ok(P.parse("@spen=brush xpen=brush\n") is None, "whole words only")
s = P.parse("@pen=charcoal\n@pen_soft=80 pen_density=60\n")
ok(s.kind == "charcoal" and near(s.soft, 0.8, 1e-9) and near(s.density, 0.6, 1e-9), "charcoal's keys")
d = Style = P.Style()
ok((d.kind, d.width, d.soft, d.density, d.nib, d.angle) == ("pen", 0.8, 0.5, 1.0, 0.35, 45.0), "the page's defaults (ps_init)")
with tempfile.TemporaryDirectory() as t:
    f = os.path.join(t, "eink.conf")
    open(f, "w").write("@pen=brush\n@pen_width=1.4\n")
    P._cache["path"] = None
    a = P.load(f, max_age=0)
    ok(a and a.kind == "brush" and a.width == 1.4, "load reads the file")
    open(f, "w").write("@pen=pen\n@pen_width=2\n* ink=off\n")
    os.utime(f, ns=(1, 2 * 10 ** 18))
    b = P.load(f, max_age=0)
    ok(b and b.kind == "pen" and b.width == 2.0, "and again when it changed")
    ok(P.load(os.path.join(t, "none"), max_age=0) is None, "a missing file: none")

# ---- the daemon's numbers (epd-penstyle.c ps_build at 9 px/mm) ----------------------------------------
sh = lambda **kv: P.shape(P.Style(**kv), 9)  # noqa: E731
dmin, dmax, sp, tp, el, an = sh()
ok(near(dmax, 7.2, 0.01) and near(dmin, 3.09, 0.05), "the default pen is the built-in 3-7 disc: %.2f-%.2f" % (dmin, dmax))
ok(near(sh(width=3)[1], 27, 0.01) and near(P.shape(P.Style(width=3), 18)[1], 54, 0.01), "3 mm = 27 px; a denser canvas: more px")
b = sh(kind="brush", width=1)
ok(near(b[0], 1.5, 0.01) and b[1] == 9 and b[3] == 2.5, "brush: a light touch is 1.5 px at least, the taper is 2.5 widths")
ok(sh(kind="brush", width=1.5, soft=1)[0] == sh(kind="brush", width=1.5, soft=0)[0], "pen_soft is charcoal's")
c = sh(kind="calligraphy", width=1.2, nib=0.2, angle=40)
ok(near(c[4], 0.2, 1e-9) and near(c[5], 40, 1e-9) and near(c[0], 0.8 * c[1], 1e-9) and near(c[2], 0.04, 1e-9), "calligraphy: the nib")
ok(near(P.taper_gain(0), 0.1, 1e-9) and near(P.taper_gain(1), 1, 1e-9) and near(P.taper_gain(0.5), 0.775, 1e-9), "the taper's curve (epdb_taper_gain)")
# charcoal's mask is the daemon's, byte for byte (its test holds the same checksum)
m = P.grain(P.grain_pd(0.6, 0.5, 0.2), 0.5)
h = 2166136261
for x in m:
    h = ((h ^ x) * 16777619) & 0xFFFFFFFF
ok(h == 0xC45E9A2C and sum(1 for x in m if x == 255) == 819 and set(m) == {0, 255}, "charcoal's grain = the daemon's mask (fnv32 %08x)" % h)
ok(P.grain_pd(1, 0.5) == 1 and P.grain_pd(0.3, 0.5) < P.grain_pd(0.6, 0.5), "a denser line = a denser mask")


# ---- the strokes against the daemon's render ---------------------------------------------------------
def render(style, ppm, pts, final=True, w=400, h=160):
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
    cr = cairo.Context(surf)
    P.stroke(cr, style, ppm, pts, (0, 0, 0), final)
    surf.flush()
    buf = surf.get_data()
    st = surf.get_stride()
    return lambda x, y: buf[y * st + x * 4 + 3]       # the alpha


def line(x0, x1, y, p=1.0, n=None):
    n = n or int(abs(x1 - x0) / 3)
    return [(x0 + (x1 - x0) * i / n, y, p) for i in range(n + 1)]


a = render(P.Style(kind="brush", width=1.5), 9, line(50, 250, 80), final=False)
cols = {u: sum(1 for y in range(160) if a(50 + u, y) >= 128) for u in (1, 5, 10, 20, 30, 40, 60, 100)}
want = {1: 3, 5: 5, 10: 9, 20: 13, 30: 13, 40: 13, 60: 13, 100: 13}      # the daemon's engine, dithered, 1.5 mm at 9 px/mm
ok(all(near(cols[u], want[u], 2) for u in want), "brush: the width along the start = the daemon's: %s vs %s" % (list(cols.values()), list(want.values())))
a = render(P.Style(kind="brush", width=1.5), 9, line(50, 250, 80), final=True)
ok(sum(1 for y in range(160) if a(250 - 1, y) >= 128) <= 4 and sum(1 for y in range(160) if a(250 - 100, y) >= 128) >= 12,
   "brush: the finished stroke ends in a fine point, the live one does not")
ok(sum(1 for y in range(160) if render(P.Style(kind="brush", width=1.5), 9, line(50, 250, 80), final=False)(249, y) >= 128) >= 12,
   "brush: a stroke still being written has no end taper")
# a short stroke tapers over half of its length at each end: thin at both ends, full in the middle only if it can
a = render(P.Style(kind="brush", width=1.5), 9, line(50, 80, 80, n=10))
mids = sum(1 for y in range(160) if a(65, y) >= 128)
ends = [sum(1 for y in range(160) if a(x, y) >= 128) for x in (50, 79)]
ok(max(ends) <= 4 and mids >= 12, "a short stroke: fine points at both ends %s, full in the middle (%d)" % (ends, mids))
a = render(P.Style(kind="pen", width=1.0), 9, line(50, 250, 80))
ok(near(sum(1 for y in range(160) if a(150, y) >= 128), 9, 1.5), "1 mm pen = 9 px")
a = render(P.Style(kind="pen", width=1.0), 9, line(50, 250, 80, p=0.0))
ok(near(sum(1 for y in range(160) if a(150, y) >= 128), 9 * 3 / 7, 1.5), "no pressure = the thin end of the pen")
a = render(P.Style(kind="pen", width=1.0), 9, [(50 + i * 3, 80) for i in range(60)])
ok(near(sum(1 for y in range(160) if a(120, y) >= 128), 9, 1.5), "points without pressure draw at full width")


def body_ink(density, soft=0.5):
    a = render(P.Style(kind="charcoal", width=2, density=density, soft=soft), 9, line(50, 350, 80, n=100), w=400)
    D = 18
    n = ink = 0
    for u in range(100, 250):
        for v in range(-int(0.2 * D), int(0.2 * D) + 1):
            n += 1
            ink += a(50 + u, 80 + v) >= 128
    return 100 * ink // n


bi = [body_ink(1.0), body_ink(0.6), body_ink(0.3)]
ok(bi[0] >= 97 and near(bi[1], 57, 12) and near(bi[2], 26, 12), "charcoal: the body's ink = the daemon's (100 / 57 / 26 %%): %s" % bi)
ok(bi[0] > bi[1] + 8 > bi[2] + 16, "a lower density: fewer ink pixels")
a = render(P.Style(kind="charcoal", width=2, density=0.6), 9, line(50, 350, 80, n=100), w=400)
grey = sum(1 for y in range(160) for x in range(400) if 40 < a(x, y) < 215)
full = sum(1 for y in range(160) for x in range(400) if a(x, y) >= 215)
ok(grey < 0.12 * full, "charcoal is full ink or nothing, not a grey wash (%d mid pixels of %d ink)" % (grey, full))
# calligraphy: thick across the nib, thin along it, both ways
nib = P.Style(kind="calligraphy", width=1.2, nib=0.2, angle=40)
along = render(nib, 9, [(100 + i * 2 * math.cos(math.radians(40)), 80 - i * 2 * math.sin(math.radians(40))) for i in range(50)])
across = render(nib, 9, [(100 + i * 2 * math.cos(math.radians(130)), 80 - i * 2 * math.sin(math.radians(130))) for i in range(50)])
n_al = sum(1 for y in range(160) for x in range(400) if along(x, y) >= 128)
n_ac = sum(1 for y in range(160) for x in range(400) if across(x, y) >= 128)
ok(n_ac > 2 * n_al, "calligraphy: thick across the nib, thin along it (%d vs %d px of ink)" % (n_ac, n_al))

# ---- display only -----------------------------------------------------------------------------------
pts = [[(10 + i * 2.5, 50 + 8 * math.sin(i / 5.0), 0.3 + 0.007 * i, 1000 + i, 5.0, -3.0) for i in range(80)],
       [(30.0, 30.0)], [(20 + i, 100 + i) for i in range(30)], [(5, 5, None), (30, 5, None)]]
before = copy.deepcopy(pts)
for k in P.KINDS:
    st = P.Style(kind=k, width=1.0)
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, 200, 160)
    cr = cairo.Context(surf)
    for s in pts:
        P.stroke(cr, st, 9, s, (0, 0, 0), True)
    ink = P.Ink(st, 9, (0, 0, 0))
    ink.paint(cr, pts[:3], live=pts[3])
    ink.paint(cr, pts[:3], live=pts[3])
ok(pts == before and all(type(a) is type(b) for s, t in zip(pts, before) for a, b in zip(s, t)), "painting every kind leaves the caller's points exactly as they were")

# ---- the cache ---------------------------------------------------------------------------------------
st = P.Style(kind="charcoal", width=1.0, density=0.7)
ink = P.Ink(st, 9, (0, 0, 0))
strokes = [line(10 + 5 * i, 80 + 5 * i, 20 + 12 * i) for i in range(6)]
surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, 400, 160)
cr = cairo.Context(surf)
ink.paint(cr, strokes)
ok(len(ink.cache) == 6, "finished strokes are drawn once each (cache of %d)" % len(ink.cache))
keep = dict(ink.cache)
ink.paint(cr, strokes)
ok(all(ink.cache[k] is keep[k] for k in keep), "a repaint reuses them")
ink.paint(cr, strokes[:3])
ok(len(ink.cache) == 6, "the cache is kept least-recently-used (a canvas drawn in pieces shares it)")
ink.MAX_PIXELS = 1
ink.paint(cr, strokes[:3])
ok(ink.pixels == 0 and not ink.cache, "... and bounded by pixels: the oldest go first")
ink.MAX_PIXELS = 8_000_000
ink.forget()
ink.paint(cr, strokes[:3])
surf2 = cairo.ImageSurface(cairo.FORMAT_ARGB32, 400, 160)
cr2 = cairo.Context(surf2)
for s in strokes[:3]:
    P.stroke(cr2, st, 9, s, (0, 0, 0), True)
surf3 = cairo.ImageSurface(cairo.FORMAT_ARGB32, 400, 160)
ink2 = P.Ink(st, 9, (0, 0, 0))
ink2.paint(cairo.Context(surf3), strokes[:3])
surf2.flush()
surf3.flush()
ok(bytes(surf2.get_data()) == bytes(surf3.get_data()), "cached = drawn directly")
import time  # noqa: E402
big = [line(10 + 60 * (i % 6), 70 + 60 * (i % 6), 10 + 4 * (i // 6 % 30), p=0.5 + (i % 5) / 10, n=20) for i in range(200)]   # a page of letter-sized strokes (60 px)
t0 = time.time()
inkb = P.Ink(P.Style(kind="brush", width=1.0), 4.5, (0, 0, 0))
cb = cairo.Context(cairo.ImageSurface(cairo.FORMAT_ARGB32, 400, 160))
inkb.paint(cb, big)
t1 = time.time()
inkb.paint(cb, big)
t2 = time.time()
print("     200 strokes of 20 points, 60 px long: first paint %.0f ms, repaint %.0f ms" % ((t1 - t0) * 1000, (t2 - t1) * 1000))
ok(t2 - t1 < 0.25, "a repaint of a page of 200 strokes is quick")

# no grey: every pixel is ink or paper (as the panel's preview is), so the daemon has nothing to settle; also at a scale
def partial(surf):
    surf.flush()
    d = bytes(surf.get_data())
    return sum(1 for i in range(3, len(d), 4) if 0 < d[i] < 255)


for kind in ("pen", "brush", "charcoal", "calligraphy"):
    for sc in (1.0, 2.0):
        st = P.Style(kind=kind, width=1.4, soft=0.8, density=0.6)
        pts = [(20 + 3 * i, 40 + 12 * math.sin(i / 6.0), 5 * i, 0.3 + 0.6 * math.sin(math.pi * i / 59)) for i in range(60)]
        for live in (False, True):
            sf = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(260 * sc), int(90 * sc))
            c = cairo.Context(sf)
            c.scale(sc, sc)
            ink = P.Ink(st, 9.0, (0, 0, 0))
            ink.paint(c, [] if live else [pts], live=pts if live else None)
            ok(partial(sf) == 0, "%s at x%g, %s: no grey pixel" % (kind, sc, "under the pen" if live else "lifted"))
            if not live:
                sf2 = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(260 * sc), int(90 * sc))
                c2 = cairo.Context(sf2)
                c2.scale(sc, sc)
                P.stroke(c2, st, 9.0, pts, (0, 0, 0), True)
                sf2.flush()
                a, b = bytes(sf.get_data()), bytes(sf2.get_data())
                diff = sum(1 for i in range(3, len(a), 4) if a[i] != b[i])
                ok(diff <= 0.01 * max(1, sum(1 for i in range(3, len(a), 4) if a[i])), "%s at x%g: the cached blit = drawn directly (%d px differ)" % (kind, sc, diff))
sys.exit(1 if fails else 0)
