#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""The pencil's three ways to the same pixels: glassine_ui._hand's lines filled as they are, the
same kept by glassine_ui._pencil, and libglassine-ui called by it. Every box and rule here is
drawn by each, on whole and broken scales, the first time and again, and compared byte for byte.

test_pencil.py LIB     LIB: out/libglassine-ui.so.1
test_pencil.py --time  how long a screen of boxes and rules takes each way"""
import os
import sys
import time

import cairo

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "python"))
from glassine_ui import _hand, _pencil, paint as P  # noqa: E402

fails = 0
TIME = sys.argv[1:] == ["--time"]
LIB = os.path.join(ROOT, "out", "libglassine-ui.so.1") if TIME else os.path.abspath(sys.argv[1])


def ok(cond, what):
    global fails
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails += 1


def load(name):
    os.environ["GLASSINE_UI_LIB"] = name
    return _pencil._load()


native = load(LIB)
ok(native is not None, "the library is found and answers for a pycairo context")
ok(load("") is None, "GLASSINE_UI_LIB empty: no library")
ok(load("/nonexistent/lib.so") is None, "a library that isn't there: none, and no error")
ok(load("libc.so.6") is None and load("libm.so.6") is None, "a library without the pencil: none, and no error")

SHAPES = [("outline", x, y, w, h, r, lw)
          for x, y, w, h, r, lw in (
              (20, 20, 660, 890, [14] * 4, 2), (20.5, 31.25, 180, 74, [10, 4, 0, 22], 1.5), (3, 3, 30, 30, [15] * 4, 2),
              (40, 60, 24, 20, [6] * 4, 1), (40, 60, 4, 400, [0] * 4, 2.5), (10, 200, 700, 12.4, [99] * 4, 3),
              (40, 60, 2, 40, [1] * 4, 2), (1, 1, 5, 5, [2] * 4, 1))]
SHAPES += [(kind, x, y, w, lw) for kind in ("line", "squiggle")
           for x, y, w, lw in ((40, 120, 600, 2), (40.3, 121.7, 333.3, 1), (40, 300, 3, 2), (0, 400, 1400, 3.5))]


def plain(cr, kind, *a):
    """_hand's own polygons"""
    if kind == "outline":
        x, y, w, h, r, lw = a
        polys = _hand.outline(x, y, w, h, r, lw, _hand.seed(x, w, h))
    else:
        x, y, w, lw = a
        polys = getattr(_hand, kind)(x, y, w, lw, _hand.seed(x, w, lw))
    cr.save()
    cr.set_fill_rule(cairo.FILL_RULE_WINDING)
    cr.new_path()
    for p in polys:
        cr.move_to(*p[0])
        for q in p[1:]:
            cr.line_to(*q)
        cr.close_path()
    cr.fill()
    cr.restore()


def through(lib):
    def draw(cr, kind, *a):
        _pencil._native = lambda: lib
        getattr(_pencil, kind)(cr, *a)
    return draw


def sheet(draw, shapes, scale, times=1, clip=None, dy=0):
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, 1404, 1400)
    cr = cairo.Context(s)
    cr.scale(scale, scale)
    if clip:
        cr.rectangle(*clip)
        cr.clip()
    cr.translate(0, dy)
    for _ in range(times):
        cr.save()
        cr.set_operator(cairo.OPERATOR_CLEAR)
        cr.paint()
        cr.restore()
        cr.set_source_rgba(0.2, 0.1, 0, 1)
        for q in shapes:
            draw(cr, *q)
    s.flush()
    return bytes(s.get_data())


def timed():
    boxes = [("outline", 20, 20, 660, 890, [14] * 4, 2)] + [("outline", 700, 20 + 84 * i, 180, 74, [10] * 4, 2) for i in range(10)]
    screen = boxes + [("line", 40, 120 + 70 * i, 600, 2) for i in range(11)]
    for name, draw in (("Python, as it is", plain), ("Python, kept", through(None)), ("the library", through(native))):
        s = cairo.ImageSurface(cairo.FORMAT_RGB24, 1404, 1400)
        cr = cairo.Context(s)
        cr.scale(1.5, 1.5)
        took = []
        for _ in range(12):
            t = time.perf_counter()
            for q in screen:
                draw(cr, *q)
            took.append((time.perf_counter() - t) * 1e3)
        print("%-18s first %7.1f ms   again %7.1f ms" % (name, took[0], sorted(took[1:])[5]))


if TIME:
    timed()
    sys.exit(0)

for scale in (1, 1.5, 1.8, 2):
    want = sheet(plain, SHAPES, scale)
    for name, lib in (("the library", native), ("Python, kept", None)):
        ok(sheet(through(lib), SHAPES, scale) == want, "%s draws _hand's pixels at %g" % (name, scale))
        ok(sheet(through(lib), SHAPES, scale, 2) == want, "... and again, at %g" % scale)
ok(sheet(plain, SHAPES[:1], 1) != sheet(plain, SHAPES[1:2], 1), "the comparison tells two boxes apart")

for q in SHAPES:
    want = sheet(plain, [q], 1.5)
    if sheet(through(native), [q], 1.5) != want or sheet(through(None), [q], 1.5) != want:
        ok(False, "alone: %r" % (q,))

# a part of the page drawn again: the same pixels inside it
for clip in ((0, 0, 60, 60), (300, 100, 200, 100), (21, 400, 3, 3), (690, 0, 100, 900), (0, 1200, 100, 100)):
    want = sheet(plain, SHAPES, 1, clip=clip)
    ok(all(sheet(through(lib), SHAPES, 1, clip=clip) == want for lib in (native, None)), "clipped to %r" % (clip,))

# one box at many heights is one line kept, drawn at each
col = [("outline", 700, 20 + 84.3 * i, 180, 74, [10] * 4, 2) for i in range(10)]
_pencil._kept.cache_clear()
want = sheet(plain, col, 1)
ok(sheet(through(None), col, 1) == want and _pencil._kept.cache_info().misses == 1, "ten boxes of a column are worked out once")
ok(sheet(through(native), col, 1) == want, "... and the same in the library")

# more than the library keeps (4 MB): the oldest go, and are right when they come back
many = [("outline", 5 + i / 8, 5, 1300, 1300, [14] * 4, 2) for i in range(60)]
for q in many:
    sheet(through(native), [q], 1)
ok(all(sheet(through(native), [q], 1) == sheet(plain, [q], 1) for q in (many[0], many[-1], SHAPES[0])), "lines that were dropped are drawn again")

# the caller's context stays, and the voices' own calls come through here
for name, lib in (("the library", native), ("Python", None)):
    _pencil._native = lambda lib=lib: lib
    cr = cairo.Context(cairo.ImageSurface(cairo.FORMAT_ARGB32, 200, 100))
    cr.set_line_width(5)
    cr.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
    P.box(cr, 10, 10, 100, 60, "9px", bd="2px pencil #111111", shadow="inset 0 0 0 2px #888888")
    P.rule(cr, 10, 90, 100, "2px wavy #111111")
    P.rule(cr, 10, 90, 0, "2px pencil #111111")
    ok(cr.get_line_width() == 5 and cr.get_fill_rule() == cairo.FILL_RULE_EVEN_ODD and not cr.has_current_point(),
       "%s leaves the caller's line width and fill rule, and no path" % name)

print("%d failed" % fails if fails else "all pencil checks pass")
sys.exit(1 if fails else 0)
