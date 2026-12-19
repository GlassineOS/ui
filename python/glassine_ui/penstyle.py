"""glassine_ui.penstyle: the person's default pen ink on the page (shell spec 023).

The panel daemon previews a pen stroke with the person's choice (Settings > Pen, the globals
of /etc/glassine/eink.conf); when the pen pauses, the app draws the finished stroke itself.
This module is that second drawing, so an app's ink keeps the look of the preview instead of
turning into a line of one width: it reads the same globals the daemon reads, and draws with
the daemon's numbers (epd-penstyle.c of GlassineOS/epd):

  pen          a round dab, 3/7 of the width at a light touch to the full width
  brush        a crisp round dab, a seventh of the width at a light touch (1.5 px at least); a stroke
               starts as a fine point and ends as one (TAPER widths of path each end)
  charcoal     a mask of full-ink specks: a solid body at density 100 %, grain below, an edge that
               breaks up with the softness
  calligraphy  a flat nib: an ellipse at a fixed slope on the page

The style is DISPLAY ONLY. Nothing here changes, orders, resamples or stores the points a
pen reports: paint() and stroke() only read them.

    from glassine_ui import penstyle
    st = penstyle.load()                      # the style, or None: no @pen= line = draw as before
    if st:
        penstyle.stroke(cr, st, ppm, points, (0, 0, 0), final=True)
    # or, for a canvas that repaints often, a cache of the finished strokes:
    ink = penstyle.Ink(st, ppm, (0, 0, 0)); ink.paint(cr, strokes, live=current)

points: [(x, y)] or [(x, y, pressure), ...] (longer tuples: the rest is ignored), pressure 0..1
or None (full); `at` names another index of a longer tuple that holds the pressure (a pen report
(x, y, time, pressure, tilt_x, tilt_y) has it at 3). ppm: the canvas's pixels per millimetre.
Python 3 and pycairo.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import math
import os

KINDS = ("pen", "brush", "charcoal", "calligraphy")
CONF = "/etc/glassine/eink.conf"
CONF_ENV = "GLASSINE_EINK_CONF"             # another file (the tests)
TAPER = 2.5                                  # a brush's taper, in widths of path, each end
TAPER_FLOOR = 0.1                            # ... starting at a tenth of the size
GRAIN_S, GRAIN_V = 32, 8                     # charcoal's mask: S x S px, V variants
GRAIN_SEED = 0x2545F491
SPACING = {"pen": 0.25, "brush": 0.1, "charcoal": 0.2}

# the ranges and defaults of epd-penstyle.c (ps_init, ps_apply)
RANGE = {"pen_width": (0.3, 3.0), "pen_soft": (0.0, 100.0), "pen_density": (20.0, 100.0),
         "pen_nib": (10.0, 100.0), "pen_angle": (0.0, 180.0)}


class Style:
    """kind, width (mm at full pressure), soft, density, nib (0..1), angle (degrees ccw from horizontal)"""

    def __init__(self, kind="pen", width=0.8, soft=0.5, density=1.0, nib=0.35, angle=45.0):
        self.kind, self.width, self.soft, self.density, self.nib, self.angle = kind, width, soft, density, nib, angle

    def key(self):
        return (self.kind, round(self.width, 3), round(self.soft, 3), round(self.density, 3), round(self.nib, 3),
                round(self.angle, 2))

    def __eq__(self, o):
        return isinstance(o, Style) and self.key() == o.key()

    def __repr__(self):
        return "Style%r" % (self.key(),)


def from_settings(kind, width, soft=50, density=100, nib=35, angle=45):
    """a Style from Settings' values (width in mm; soft, density, nib in percent; angle in degrees)"""
    return Style(kind, float(width), soft / 100.0, density / 100.0, nib / 100.0, float(angle))


# ---- the file: read as the panel daemon reads it ------------------------------------------

def _word(cmd, key):
    """the value text of the whole word key= in cmd (the last one), or None (epd-penstyle.c word())"""
    hit = None
    n = len(key)
    p = cmd.find(key)
    while p >= 0:
        if cmd[p + n:p + n + 1] == "=" and (p == 0 or cmd[p - 1] in " \t\n@"):
            hit = cmd[p + n + 1:]
        p = cmd.find(key, p + n)
    return hit


def _num(v, lo, hi):
    """strtof's prefix, clamped; None when it is no number"""
    i = 0
    while i < len(v) and v[i] in " \t":
        i += 1
    j = i
    seen = False
    if j < len(v) and v[j] in "+-":
        j += 1
    while j < len(v) and (v[j].isdigit() or v[j] == "."):
        seen = seen or v[j].isdigit()
        j += 1
    if not seen:
        return None
    if j < len(v) and v[j] in "eE":
        k = j + 1
        if k < len(v) and v[k] in "+-":
            k += 1
        if k < len(v) and v[k].isdigit():
            while k < len(v) and v[k].isdigit():
                k += 1
            j = k
    try:
        f = float(v[i:j])
    except ValueError:
        return None
    if f != f:
        return None
    return min(max(f, lo), hi)


def apply(state, cmd):
    """one line's words (what follows a '@') onto state = [active, Style]; returns state"""
    v = _word(cmd, "pen")
    if v is not None:
        for k in KINDS:
            if v.startswith(k):
                state[0], state[1].kind = True, k
                break
        else:
            if v.startswith("default"):
                state[0] = False
    st = state[1]
    for key, attr, div in (("pen_width", "width", 1), ("pen_soft", "soft", 100), ("pen_density", "density", 100),
                           ("pen_nib", "nib", 100), ("pen_angle", "angle", 1)):
        v = _word(cmd, key)
        if v is not None:
            f = _num(v, *RANGE[key])
            if f is not None:
                setattr(st, attr, f / div)
    return state


def parse(text):
    """the Style the globals of an eink.conf text name, or None (no @pen=, or @pen=default: the app draws as before)"""
    state = [False, Style()]
    for line in text.splitlines():
        line = line.lstrip()
        if line.startswith("@"):
            apply(state, line[1:])
    return state[1] if state[0] else None


_cache = {"path": None, "mtime": None, "at": 0.0, "style": None}


def load(path=None, max_age=1.0):
    """parse() of the file (default /etc/glassine/eink.conf, or $GLASSINE_EINK_CONF), re-read when it changed,
    looked at no more often than every max_age seconds; None when it is missing or has no pen choice"""
    import time
    path = path or os.environ.get(CONF_ENV) or CONF
    c = _cache
    now = time.monotonic()
    if c["path"] == path and now - c["at"] < max_age:
        return c["style"]
    try:
        mt = os.stat(path).st_mtime_ns
    except OSError:
        mt = None
    if c["path"] != path or c["mtime"] != mt:
        style = None
        if mt is not None:
            try:
                with open(path, encoding="utf-8", errors="replace") as f:
                    style = parse(f.read())
            except OSError:
                style = None
        c.update(path=path, mtime=mt, style=style)
    c["at"] = now
    return c["style"]


# ---- the shapes (epd-penstyle.c ps_build) -------------------------------------------------

def _clamp(v, lo, hi):
    return lo if not v >= lo else hi if v > hi else v


def shape(style, ppm):
    """(dmin, dmax, spacing, taper widths, elongation, angle degrees ccw): the dab's diameter at no and at full pressure
    in the canvas's px, its spacing (diameters), the start/end taper, a nib's thickness ratio and slope"""
    W = _clamp(style.width * ppm, 1.0, 60.0 * max(1.0, ppm / 9.0))
    k = style.kind
    if k == "brush":
        return _clamp(W / 7, 1.5, W), W, SPACING["brush"], TAPER, 1.0, 0.0
    if k == "charcoal":
        return _clamp(W * 0.35, 1.5, W), W, SPACING["charcoal"], 0.0, 1.0, 0.0
    if k == "calligraphy":
        e = _clamp(style.nib, 0.1, 1.0)
        return W * 0.8, W, _clamp(0.2 * e, 0.04, 0.25), 0.0, e, style.angle
    return _clamp(W * 3 / 7, 1.0, W), W, SPACING["pen"], 0.0, 1.0, 0.0


def taper_gain(u):
    """the size factor at u = distance run / taper length: 0.1 at 0 to 1 at 1 (epdb_taper_gain)"""
    u = _clamp(u, 0.0, 1.0)
    return TAPER_FLOOR + (1 - TAPER_FLOOR) * (1 - (1 - u) * (1 - u))


# ---- charcoal's grain: the same mask as epd_penstyle's ps_grain ------------------------------

def _edge(r, soft):
    rc = 1 - 0.85 * soft
    return 1.0 if r <= rc else 0.0 if r >= 1 else (1 - r) / (1 - rc)


def grain_pd(density, soft, spacing=SPACING["charcoal"]):
    """the mask's per-dab ink probability that gives `density` at the centre of a line (ps_grain_pd)"""
    if density >= 0.999:
        return 1.0
    lo, hi = 0.0, 1.0
    n = int(1 / spacing + 0.5)
    for _ in range(30):
        pd = (lo + hi) / 2
        none = 1.0
        for i in range(n):
            u = abs((i + 0.5) / n * 2 - 1)
            none *= 1 - pd * _edge(u, soft)
        if 1 - none < density:
            lo = pd
        else:
            hi = pd
    return (lo + hi) / 2


def grain(pd, soft, S=GRAIN_S, V=GRAIN_V):
    """bytes S*S*V, each 255 or 0 (ps_grain: xorshift32, one draw per pixel in row order, variant after variant)"""
    out = bytearray(S * S * V)
    x = GRAIN_SEED
    f32 = lambda v: v & 0xFFFFFFFF  # noqa: E731
    i = 0
    for _v in range(V):
        for j in range(S):
            w = (j + 0.5) / S * 2 - 1
            for ii in range(S):
                u = (ii + 0.5) / S * 2 - 1
                r = math.sqrt(u * u + w * w)
                x = f32(x ^ (x << 13))
                x ^= x >> 17
                x = f32(x ^ (x << 5))
                q = (x >> 8) * (1.0 / 16777216)
                if r < 1 and q < pd * _edge(r, soft):
                    out[i] = 255
                i += 1
    return out


_masks = {}


def _mask_patterns(style):
    """cairo patterns (nearest filter) of the charcoal masks for the style's softness and density"""
    import cairo
    key = (round(style.soft, 3), round(style.density, 3))
    m = _masks.get(key)
    if m is None:
        data = grain(grain_pd(style.density, style.soft), style.soft)
        m = []
        n = GRAIN_S * GRAIN_S
        for v in range(GRAIN_V):
            surf = cairo.ImageSurface(cairo.FORMAT_A8, GRAIN_S, GRAIN_S)
            buf = surf.get_data()
            st = surf.get_stride()
            for j in range(GRAIN_S):
                buf[j * st:j * st + GRAIN_S] = bytes(data[v * n + j * GRAIN_S:v * n + (j + 1) * GRAIN_S])
            surf.mark_dirty()
            p = cairo.SurfacePattern(surf)
            p.set_filter(cairo.FILTER_NEAREST)
            m.append((surf, p))
        if len(_masks) > 8:
            _masks.clear()
        _masks[key] = m
    return m


# ---- the dabs of a stroke ----------------------------------------------------------------

def _pts(points, at=2):
    """[(x, y, p)] with p in 0..1 (None = full): read only, the caller's list is untouched"""
    out = []
    for q in points:
        p = q[at] if len(q) > at and q[at] is not None else 1.0
        out.append((float(q[0]), float(q[1]), _clamp(float(p), 0.0, 1.0)))
    return out


def dabs(style, ppm, points, final=True, at=2):
    """[(x, y, diameter)] along the path, the diameters the daemon's dabs have (pressure, the start taper) plus, for a
    final stroke, the end taper. A stroke shorter than two tapers tapers over half of its length at each end"""
    dmin, dmax, spacing, taper, _e, _a = shape(style, ppm)
    pts = _pts(points, at)
    if not pts:
        return []
    out = []
    total = 0.0
    for i in range(1, len(pts)):
        total += math.hypot(pts[i][0] - pts[i - 1][0], pts[i][1] - pts[i - 1][1])
    tl = taper * dmax
    if final and tl > 0 and total < 2 * tl:
        tl = total / 2

    def d_at(p, run):
        d = dmin + (dmax - dmin) * p
        if tl > 0:
            g = taper_gain(run / tl)
            if final:
                g = min(g, taper_gain((total - run) / tl))
            d *= g
        return max(d, 0.5)

    x0, y0, p0 = pts[0]
    out.append((x0, y0, d_at(p0, 0.0)))
    run = 0.0
    carry = 0.0
    for i in range(1, len(pts)):
        x1, y1, p1 = pts[i]
        seg = math.hypot(x1 - x0, y1 - y0)
        if seg <= 0:
            continue
        step = max(1.0, spacing * (dmin + (dmax - dmin) * p1))
        pos = step - carry
        while pos <= seg:
            f = pos / seg
            out.append((x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, d_at(p1, run + pos)))
            pos += step
        carry = seg - (pos - step)
        run += seg
        x0, y0 = x1, y1
    if final and len(pts) > 1 and (x0, y0) != (out[-1][0], out[-1][1]):
        out.append((x0, y0, d_at(pts[-1][2], total)))
    return out


def stroke(cr, style, ppm, points, color, final=True, clip=None, at=2):
    """draw one stroke in the cairo context's user space. color (r, g, b); final: the end is known (a lifted stroke) and
    tapers; clip (x0, y0, x1, y1): only dabs reaching this rectangle are drawn (default: the context's clip extents)"""
    import cairo
    if not points:
        return
    dmin, dmax, spacing, taper, el, ang = shape(style, ppm)
    r, g, b = color[:3]
    if clip is None:
        clip = cr.clip_extents()
    cx0, cy0, cx1, cy1 = clip
    cr.save()
    cr.set_source_rgb(r, g, b)
    cr.set_antialias(cairo.ANTIALIAS_NONE)          # like the panel's preview: every pixel ink or paper, no grey to settle
    if style.kind == "charcoal":
        masks = _mask_patterns(style)
        seed = [GRAIN_SEED]
    ds = dabs(style, ppm, points, final, at)
    for n, (x, y, d) in enumerate(ds):
        rad = d / 2
        if x + rad < cx0 or x - rad > cx1 or y + rad < cy0 or y - rad > cy1:
            continue
        if style.kind == "charcoal":
            seed[0] ^= (seed[0] << 13) & 0xFFFFFFFF
            seed[0] ^= seed[0] >> 17
            seed[0] ^= (seed[0] << 5) & 0xFFFFFFFF
            surf, pat = masks[seed[0] % GRAIN_V]
            cr.save()
            cr.translate(x - rad, y - rad)
            cr.scale(d / GRAIN_S, d / GRAIN_S)
            cr.mask(pat)
            cr.restore()
        elif el < 0.9999:
            cr.save()
            cr.translate(x, y)
            cr.rotate(-math.radians(ang))
            cr.scale(1.0, el)
            cr.arc(0, 0, rad, 0, 2 * math.pi)
            cr.fill()
            cr.restore()
        else:
            cr.arc(x, y, rad, 0, 2 * math.pi)
            cr.fill()
    cr.restore()


def bbox(style, ppm, points):
    """(x0, y0, x1, y1) of what a stroke can touch"""
    _dmin, dmax, *_ = shape(style, ppm)
    xs = [q[0] for q in points]
    ys = [q[1] for q in points]
    m = dmax * 0.75 + 2
    return min(xs) - m, min(ys) - m, max(xs) + m, max(ys) + m


class Ink:
    """a canvas's painter: finished strokes are drawn once into a small surface each and blitted after (a page of
    writing repaints in a few milliseconds); the stroke being written (live) is drawn directly, without the end taper.
    The caller's lists are only read. A stroke is known again by its list (identity, length, first and last point):
    a stroke whose points change without changing those is not redrawn, so a program replaces a list to change one.
    The surfaces are kept least-recently-used within MAX_PIXELS, so one painter can serve a canvas drawn in pieces
    (a stroke's corner of a page) and several areas at once.
    at: the index of the pressure in a longer point tuple (see the module)."""

    MAX_PIXELS = 8_000_000

    def __init__(self, style, ppm, color=(0, 0, 0), at=2):
        self.style, self.ppm, self.color, self.at = style, ppm, color, at
        self.cache = {}                  # key -> [bbox, surface or None, ox, oy], least recently used first
        self.pixels = 0

    def forget(self):
        self.cache.clear()
        self.pixels = 0

    def _touch(self, k, e):
        self.cache.pop(k, None)
        self.cache[k] = e

    def _trim(self):
        while self.pixels > self.MAX_PIXELS and self.cache:
            k = next(iter(self.cache))
            e = self.cache.pop(k)
            if e[1] is not None:
                self.pixels -= e[1].get_width() * e[1].get_height()

    def paint(self, cr, strokes, live=None):
        """strokes: lists of points, finished (`live` is not one of them unless it is the same list: it is then drawn
        live); live: the points of the stroke under the pen, or None"""
        import cairo
        x0, y0, x1, y1 = cr.clip_extents()
        m = cr.get_matrix()
        sc = m.xx if abs(m.xy) < 1e-9 and abs(m.yx) < 1e-9 and abs(m.xx - m.yy) < 1e-9 and m.xx > 0 else 1.0
        for s in strokes:
            if not s or s is live:
                continue
            k = (id(s), len(s), s[0][0], s[0][1], s[-1][0], s[-1][1], sc)
            e = self.cache.get(k)
            if e is None:
                e = [bbox(self.style, self.ppm, s), None, 0, 0]
            self._touch(k, e)
            bx0, by0, bx1, by1 = e[0]
            if bx1 < x0 or bx0 > x1 or by1 < y0 or by0 > y1:
                continue
            if e[1] is None:
                # drawn at the context's scale (a window at GTK scale 2 gets device pixels, not an enlarged picture), its
                # origin on a device pixel, so blitting never blurs
                ox, oy = math.floor(bx0 * sc) / sc, math.floor(by0 * sc) / sc
                w, h = max(1, math.ceil((bx1 - ox) * sc)), max(1, math.ceil((by1 - oy) * sc))
                if w * h > 4_000_000:       # a huge stroke: not cached, drawn directly
                    stroke(cr, self.style, self.ppm, s, self.color, True, at=self.at)
                    continue
                surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h)
                c2 = cairo.Context(surf)
                c2.scale(sc, sc)
                c2.translate(-ox, -oy)
                stroke(c2, self.style, self.ppm, s, self.color, True, (ox, oy, ox + w / sc, oy + h / sc), self.at)
                e[1:] = [surf, ox, oy]
                self.pixels += w * h
            cr.save()
            cr.translate(e[2], e[3])
            cr.scale(1 / sc, 1 / sc)
            cr.set_source_surface(e[1], 0, 0)
            cr.paint()
            cr.restore()
        if live:
            stroke(cr, self.style, self.ppm, live, self.color, False, at=self.at)
        self._trim()
