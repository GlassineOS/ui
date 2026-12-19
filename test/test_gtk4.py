#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Host tests of the GTK 4 parts (spec 008): the repaint rules of content.Hints, icons under
either toolkit, and the area arithmetic of ink.Areas on a real window (a display is needed
for that last part: it is skipped without one)."""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "python"))
fails = 0


def ok(cond, what):
    global fails
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails += 1


# icons under both toolkits, the same pixels
code = """
import sys, gi
gi.require_version("Gtk", sys.argv[1])
from gi.repository import Gtk
from glassine_ui import paint as P
import cairo, hashlib
s = cairo.ImageSurface(cairo.FORMAT_ARGB32, 100, 100)
cr = cairo.Context(s)
r = P.icon(cr, "go-next-symbolic", 24, 50, 50, "#111111")
print(r, P.icon(cr, "no-such-icon-anywhere", 24, 50, 50, "#111111"), hashlib.md5(bytes(s.get_data())).hexdigest())
"""
res = {}
for v in ("3.0", "4.0"):
    try:
        res[v] = subprocess.run([sys.executable, "-c", code, v], capture_output=True, text=True,
                                env=dict(os.environ, PYTHONPATH=os.path.join(ROOT, "python"))).stdout.split()
    except OSError:
        pass
for v, o in res.items():
    ok(o[:2] == ["True", "False"], "icons draw under Gtk %s, a missing one is False" % v)
if len(res) == 2 and all(o[:2] == ["True", "False"] for o in res.values()):
    ok(res["3.0"][2] == res["4.0"][2], "an icon is the same pixels under Gtk 3 and Gtk 4")

# the repaint rules, no toolkit (Hints without a window: object.__new__ and the rule methods)
from glassine_ui import content  # noqa: E402
now = [0.0]
h = object.__new__(content.Hints)
h.tap_ms, h.slop, h.now = 150, 8, lambda: now[0]
h.said = h.tap_at = None
h.down = h.moved = h.step = False
h.press(10, 10)
ok(h.release() is True, "a press and release without moving is a tap")
now[0] = 1000.0
h.end_tap()
now[0] = 1100.0
ok(h.kind() == "page", "the first repaint within 150 ms of the tap's end is a page")
ok(h.kind() == "none", "the next one says nothing")
h.press(10, 10)
h.motion(14, 12)
ok(h.kind() == "none", "a movement under 8 px is no drag")
h.motion(20, 10)
ok(h.kind() == "motion", "a repaint after 8 px of movement is motion")
ok(h.kind() == "none", "one repaint per step")
ok(h.release() is False, "a drag is no tap")
ok(h.kind() == "none", "the repaint after a drag ends says nothing")
h.press(0, 0)
h.release()
now[0] = 2000.0
h.end_tap()
now[0] = 2151.0
ok(h.kind() == "none", "a repaint 150 ms after the tap's end is no page")
h.said = "page"
ok(h.kind() == "page", "the program's own word")
h.press(0, 0)
h.motion(30, 0)
h.said = "none"
ok(h.kind() == "none", "none, the program's word, beats the drag")

# the area arithmetic on a real window
try:
    import gi
    gi.require_version("Gtk", "4.0")
    from gi.repository import Gdk, Gtk, GLib
    have = Gtk.init_check() and Gdk.Display.get_default() is not None
except Exception:
    have = False
if not have:
    print("skip the window tests: no display")
else:
    from glassine_ui import ink
    win = Gtk.Window()
    win.set_default_size(400, 300)
    box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL)
    bar = Gtk.Label(label="toolbar")
    bar.set_size_request(-1, 40)
    sw = Gtk.ScrolledWindow()
    sw.set_vexpand(True)
    sw.set_margin_start(20)
    canvas = Gtk.DrawingArea()
    canvas.set_content_width(600)
    canvas.set_content_height(800)
    sw.set_child(canvas)
    box.append(bar)
    box.append(sw)
    win.set_child(box)
    areas = ink.Areas(win)
    areas.add(canvas)
    win.present()
    ctx = GLib.MainContext.default()
    for _ in range(200):
        while ctx.iteration(False):
            pass
        if win.get_mapped() and canvas.get_mapped() and canvas.get_width() > 0:
            break
    r = areas.rects()
    ox, oy = win.get_surface_transform()
    print("rects", r, "transform", ox, oy)
    ok(len(r) == 1, "one area for the canvas")
    x, y, w, hh = r[0]
    sb = sw.compute_bounds(win)[1]
    ok(x == int(sb.get_x() + ox) and y == int(sb.get_y() + oy) and x >= 20 + int(ox), "its origin is the scrolled window's (surface coordinates, decoration offset in)")
    ok(w <= 400 - 20 and hh <= 300 - 40 and w > 300 and hh > 200, "clipped by the scrolled window, not the canvas's 600x800")
    areas.remove(canvas)
    ok(areas.rects() == [], "no widget, no area")
    areas.add(canvas)
    canvas.set_visible(False)
    ok(areas.rects() == [], "a hidden widget has none")
    win.destroy()

def test_pin_scale():
    """a target of device scale 1 (a GTK 4 recording) snaps as the pinned scale says; a target with a scale of its own keeps it"""
    import cairo
    from glassine_ui import paint as P
    a = cairo.Context(cairo.ImageSurface(cairo.FORMAT_RGB24, 8, 8))
    assert P._tscale(a) == (1.0, 1.0)
    with P.pin_scale(1.5):
        assert P._tscale(a) == (1.5, 1.5)
        s = cairo.ImageSurface(cairo.FORMAT_RGB24, 8, 8)
        s.set_device_scale(2, 2)
        assert P._tscale(cairo.Context(s)) == (2.0, 2.0)
    assert P._tscale(a) == (1.0, 1.0)


test_pin_scale()
print("ok   pin_scale")
sys.exit(1 if fails else 0)
