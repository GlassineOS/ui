"""glassine_ui.content: what a program's repaints are, for a panel that chooses its
refresh by it (an e-ink panel).

A program that draws itself in one GTK window answers a tap with a new picture and
never animates, so the session's GTK module can say it for the program: the repaint
that answers a tap is a page (shown once and exact), a repaint while a finger or the
pen drags is motion (shown fast; the first repaint after the drag brings the exact
picture). Importing glassine_ui asks the module for that, for this process only;
GLASSINE_CONTENT=off in the environment keeps it off. Nothing happens without the
module or on a system whose panel takes no such advice.

say(widget, kind) names the next repaint of the widget's window itself, where the
program knows better: "page", "motion", or "none" (nothing is said for it).

GTK 4 has no modules: a GTK 4 program says it itself, with the same rules,
    content.Hints(window)
(spec 008): a tap's answer within 150 ms of the end of its handling is a page, a repaint
after the pointer moved 8 px while down is motion, the rest says nothing.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import os

ENV = "GLASSINE_CONTENT"
KINDS = ("none", "page", "motion")
# the style classes the module reads on a toplevel, and takes off when it has painted
CLASS = "glassine-content-"


def mark():
    """The value that asks the module to name this process's repaints."""
    return "auto:%d" % os.getpid()


def enable():
    """Ask for it (done at import). An environment that already decides stays: 'off',
    or 'auto' for every program that inherits it; a parent's own mark does not."""
    cur = os.environ.get(ENV, "")
    if cur in ("off", "auto"):
        return False
    os.environ[ENV] = mark()
    return True


def say(widget, kind):
    """Name the next repaint of widget's window: 'page', 'motion' or 'none'."""
    if kind not in KINDS:
        raise ValueError("content kind: %r" % (kind,))
    if hasattr(widget, "get_root"):                      # GTK 4: the window's Hints
        top = widget.get_root()
        h = getattr(top, "_glassine_hints", None)
        if h is not None:
            h.said = kind
        return
    top = widget.get_toplevel()
    ctx = top.get_style_context()
    for k in KINDS:
        if k != kind and ctx.has_class(CLASS + k):
            ctx.remove_class(CLASS + k)
    ctx.add_class(CLASS + kind)


TAP_MS = 150                    # a tap's answer is painted within this after its handling
SLOP = 8                        # px the pointer moves before it drags


class Hints:
    """GTK 4: names the repaints of a window as the session's GTK 3 module does. The window
    is a Gtk.Window; hints are sent only where the compositor offers set_content (version 4).
    Used as: content.Hints(window), once."""

    def __init__(self, window, tap_ms=TAP_MS, slop=SLOP, clock=None):
        import time
        from gi.repository import Gtk
        from . import ink
        self.window, self.tap_ms, self.slop = window, tap_ms, slop
        self.now = clock or (lambda: time.monotonic() * 1000.0)
        self.said = None            # the program's word for the next repaint ("page", "motion", "none")
        self.down = self.moved = False
        self.x0 = self.y0 = 0.0
        self.tap_at = None          # when the last tap's handling ended
        self.step = False           # a drag moved since the last repaint
        self.att = ink.attach(window)
        self.clock = None
        window._glassine_hints = self
        c = Gtk.EventControllerLegacy()
        c.set_propagation_phase(Gtk.PropagationPhase.CAPTURE)
        c.connect("event", self.on_event)
        window.add_controller(c)
        window.connect("map", self._map)
        window.connect("unmap", self._unmap)
        if window.get_mapped():
            self._map(window)

    def _map(self, w):
        clk = w.get_frame_clock()
        if clk is not None and self.clock is None:
            self.clock = clk
            self.hid = clk.connect("before-paint", lambda c: self.painting())

    def _unmap(self, w):
        if self.clock is not None:
            try:
                self.clock.disconnect(self.hid)
            except Exception:
                pass
            self.clock = None

    # ---- the rules (no toolkit in them: the tests call them)

    def press(self, x, y):
        self.down, self.moved, self.x0, self.y0 = True, False, x, y

    def motion(self, x, y):
        if self.down:
            if not self.moved and (abs(x - self.x0) >= self.slop or abs(y - self.y0) >= self.slop):
                self.moved = True
            if self.moved:
                self.step = True

    def release(self):
        """-> True when it was a tap: its handling ends, then the clock starts (end_tap)"""
        tap = self.down and not self.moved
        self.down = False
        self.step = False           # what is painted now is the drag's result, no step
        return tap

    def end_tap(self):
        self.tap_at = self.now()

    def cancel(self):
        self.down = False
        self.step = False

    def kind(self):
        """what the repaint now is: 'page', 'motion' or None (nothing is said)"""
        said, self.said = self.said, None
        if said is not None:
            kind = said
        elif self.tap_at is not None and self.now() - self.tap_at < self.tap_ms:
            kind = "page"
        elif self.step:
            kind = "motion"
        else:
            kind = "none"
        self.tap_at = None          # the first repaint after a tap only
        self.step = False           # one repaint per step
        return kind

    # ---- GTK 4

    def on_event(self, ctl, ev):
        from gi.repository import Gdk, GLib
        if ev is None:
            return False
        t = ev.get_event_type()
        E = Gdk.EventType
        if t in (E.BUTTON_PRESS, E.TOUCH_BEGIN):
            x, y = ev.get_position()[-2:]
            self.press(x, y)
        elif t in (E.MOTION_NOTIFY, E.TOUCH_UPDATE):
            x, y = ev.get_position()[-2:]
            self.motion(x, y)
        elif t in (E.BUTTON_RELEASE, E.TOUCH_END):
            if self.release():
                # counted from the end of the program's handling: it runs before any repaint
                GLib.idle_add(self._end_tap, priority=GLib.PRIORITY_HIGH)
        elif t == E.TOUCH_CANCEL:
            self.cancel()
        return False

    def _end_tap(self):
        self.end_tap()
        return False

    def painting(self):
        k = self.kind()
        if k == "none":
            return
        s = self.att.surface()
        if s is not None and s.set_content(k):
            from . import ink
            ink.log('content %s "%s"' % (k, self.att.title()))
