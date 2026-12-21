"""Drawing in the voices: the design's CSS values on cairo (glassine-ui Python API v1).

Everything the design uses is drawn with hard edges (no blur), so the CSS
values are exact recipes:
  box(cr, x, y, w, h, radius, bg, shadow, border)   an element with its
      background, box-shadows (outer below, inset above the background) and
      border, in the CSS order
  rule(cr, x, y, w, border)                          a border-bottom line
  text(...)                                          a CSS font shorthand on Pango
  icon(...)                                          an icon-theme icon in one colour
  decoration, divider, underlay                      the voice's ornaments (specs/005-decorations)
Units are logical px (the caller scales cairo to the panel). Nothing animates or
redraws by itself: each call draws once.

Text is drawn at the size glassine_ui.size gives its font (the text size and the
minimums: size.set_metrics); font() answers with that size. At a fractional scale
(an interface factor of 1.6, 1.8, 2.4) box, rule and fill put their edges on whole
device pixels, with borders, shadows and rules a whole number of device pixels
thick and never under one, and icon draws at the device resolution; at a whole scale
they draw the values as given. dev_scale, snap_x, snap_y and snap_len do the same
for a program's own shapes.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import ctypes
import math
import os
import re

import cairo
import gi
gi.require_version("Pango", "1.0")
gi.require_version("PangoCairo", "1.0")
from gi.repository import Pango, PangoCairo  # noqa: E402

from . import size as _size  # noqa: E402
from . import _pencil  # noqa: E402
from ._motifs import MOTIFS  # noqa: E402

# ---- values ---------------------------------------------------------------------


def color(s):
    """'#rrggbb' | '#rgb' | 'rgba(r,g,b,a)' | 'transparent' -> (r, g, b, a) or None"""
    s = (s or "").strip()
    if not s or s in ("none", "transparent"):
        return None
    if s.startswith("#"):
        h = s[1:]
        if len(h) == 3:
            h = "".join(c * 2 for c in h)
        a = int(h[6:8], 16) / 255 if len(h) == 8 else 1.0
        return (int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255, a)
    m = re.match(r"rgba?\(([^)]*)\)", s)
    if m:
        p = [float(v) for v in m.group(1).split(",")]
        return (p[0] / 255, p[1] / 255, p[2] / 255, p[3] if len(p) > 3 else 1.0)
    return None


def px(s, ref=0.0):
    """'12px' | '50%' (of ref) | '0' -> float"""
    s = str(s).strip()
    if s.endswith("%"):
        return float(s[:-1]) / 100 * ref
    return float(s[:-2]) if s.endswith("px") else float(s or 0)


def radii(s, w, h):
    """CSS border-radius (1 or 4 values) -> [tl, tr, br, bl], clamped"""
    v = [px(p, min(w, h)) for p in str(s or "0").split()]
    v = (v * 4)[:4] if len(v) == 1 else (v + v[:2])[:4] if len(v) == 2 else (v + [v[1]])[:4] if len(v) == 3 else v[:4]
    lim = min(w, h) / 2
    return [min(r, lim) for r in v]


_SPLIT = re.compile(r",(?![^(]*\))")


def shadows(s):
    """box-shadow list -> [(inset, x, y, spread, rgba)] in CSS order (first on top); inset is 2 for
    "inset pencil 0 0 0 2px #111", a ring drawn round the box by hand"""
    out = []
    for part in _SPLIT.split(s or ""):
        part = part.strip()
        if not part or part == "none":
            continue
        inset = part.startswith("inset")
        if inset:
            part = part[5:].strip()
            if part.startswith("pencil"):
                inset, part = 2, part[6:].strip()
        m = re.match(r"(.*?)\s*((?:#|rgba?\().*)$", part)
        nums, col = (m.group(1), m.group(2)) if m else (part, "#000")
        n = [px(v) for v in nums.split()]
        n += [0] * (4 - len(n))
        out.append((inset, n[0], n[1], n[3], color(col)))
    return out


def border(s):
    """'1.5px solid #111' -> (width, style, rgba) or None"""
    s = (s or "").strip()
    if not s or s == "none":
        return None
    w, style, col = 1.0, "solid", "#000"
    for p in re.split(r"\s+(?![^(]*\))", s):
        if p.endswith("px") or re.match(r"^[\d.]+$", p):
            w = px(p)
        elif p in ("solid", "dashed", "dotted", "double", "wavy", "pencil"):
            style = p
        else:
            col = p
    return (w, style, color(col))


_FONT = re.compile(r"^(?:(italic)\s+)?(?:(\d{3})\s+)?([\d.]+)px(?:/([\d.]+(?:px)?))?\s+(.+)$")
_fonts = {}

# ---- the person's font (specs/006-screen-and-font) -------------------------------------

AUTOGRAPH = "Autograph"
_font = {"seen": None, "there": False, "ratio": {}}


def autograph_installed():
    """is there an Autograph to use? It is made anew as the person writes: its files get a new name
    and their directory a new time. The fonts are looked up again then"""
    x = os.environ.get("XDG_DATA_HOME") or ""
    d = x if x.startswith("/") else os.path.join(os.environ.get("HOME") or "", ".local", "share")
    try:
        t = os.stat(os.path.join(d, "fonts", "glassine-handwriting")).st_mtime_ns
    except OSError:
        t = 0
    if _font["seen"] == t:
        return _font["there"]
    if _font["seen"] is not None:
        try:
            ctypes.CDLL("libfontconfig.so.1").FcInitReinitialize()
        except (OSError, AttributeError):
            pass
        PangoCairo.FontMap.set_default(PangoCairo.FontMap.new())
    _fonts.clear()
    names = {f.get_name() for f in PangoCairo.FontMap.get_default().list_families()}
    _font.update(seen=t, there=AUTOGRAPH in names, ratio={})
    return _font["there"]


def _small_height(family):
    """the mean height of five small letters of family at 100 px"""
    l = Pango.Layout(PangoCairo.FontMap.get_default().create_context())
    d = Pango.FontDescription()
    d.set_family(family)
    d.set_absolute_size(100 * Pango.SCALE)
    l.set_font_description(d)
    n = 0
    for c in "xnoea":
        l.set_text(c, -1)
        n += l.get_extents()[0].height
    return n / 5 / Pango.SCALE


def autograph_ratio(family):
    """the size of Autograph where it stands in for family, whose own size is 1: its small letters
    as high as the family's. None: the text keeps its family (not chosen, not installed, or a
    family of a fixed width)"""
    if _size.font_choice() != "autograph" or "mono" in family.lower() or not autograph_installed():
        return None
    r = _font["ratio"]
    if family not in r:
        a, b = _small_height(AUTOGRAPH), _small_height(family)
        r[family] = max(0.8, min(1.5, b / a if a > 0 and b > 0 else 1))
    return r[family]


def gtk_font(s):
    """a GTK font name ("Source Serif 4 11": a family and a size) -> the one to set for the
    desktop's apps: the same, or Autograph at the size that fits where the person chose it (the
    file is read again)"""
    _size.set_font(_size.read_font())
    fam, size = s.rsplit(None, 1)
    r = autograph_ratio(fam)
    return "%s %g" % (AUTOGRAPH, round(float(size) * r * 2) / 2) if r else s


def font(s, weight=None, grow=True):
    """CSS font shorthand ("italic 500 22px/1.1 'EB Garamond',serif") ->
    (Pango.FontDescription, line-height factor or None). Anything else raises
    ValueError, as tools/gen-voices does for the same input. The description has the
    size the style is drawn at (glassine_ui.size.text_px: the text size and the
    minimums); grow=False gives the design's size. The line height stays a factor of
    the font size, so a line box grows with its text."""
    own = _size.font_choice() == "autograph" and autograph_installed()
    key = (s, weight, grow and _size.metrics(), own)
    if key in _fonts:
        return _fonts[key]
    m = _FONT.match(s.strip()) if isinstance(s, str) else None
    if not m:
        raise ValueError("font: %r" % (s,))
    italic, w, size, lh, fam = m.groups()
    fam = fam.split(",")[0].strip().strip("'\"")
    ratio = autograph_ratio(fam)
    d = Pango.FontDescription()
    d.set_family(AUTOGRAPH if ratio else fam)
    d.set_absolute_size((_size.text_px(float(size)) if grow else float(size)) * (ratio or 1) * Pango.SCALE)
    weight = int(weight or w or 400)
    d.set_weight(700 if ratio and weight > 500 else weight)     # Autograph's one weight is thickened from bold on
    if italic and not ratio:                      # Autograph has no italic: a hand's slant is its own
        d.set_style(Pango.Style.ITALIC)
    if lh and lh.endswith("px"):                  # a line-height in px ("13px/21px") -> a factor
        lh = float(lh[:-2]) / float(size)
    _fonts[key] = (d, float(lh) if lh else None)
    return _fonts[key]


# ---- shapes -----------------------------------------------------------------------


_pinned = None


class pin_scale:
    """for a context whose target does not know the pixels it is rasterised at: GTK 4 hands a draw
    function a recording that it replays at the surface's scale (1.608333 ...). Inside
    `with pin_scale(n):` such a context (target device scale 1) snaps, draws icons and measures as if
    its target had device scale n. A target with a device scale of its own keeps it."""

    def __init__(self, n):
        self.n = n

    def __enter__(self):
        global _pinned
        self.was, _pinned = _pinned, self.n
        return self

    def __exit__(self, *a):
        global _pinned
        _pinned = self.was


def _tscale(cr):
    """the target's device scale (dx, dy): its own, or the pinned one for a target without"""
    dx, dy = cr.get_target().get_device_scale()
    if _pinned is not None and dx == 1.0 and dy == 1.0:
        return _pinned, _pinned
    return dx, dy


def _snap(cr, frac=False):
    """(s, tx, ty): device px = logical x s + t, for a context that only scales (the same
    both ways) and moves; s includes the target's device scale. None otherwise, and
    with frac at a whole scale (which draws the values as given)"""
    m = cr.get_matrix()
    dx, dy = _tscale(cr)
    if m.xy or m.yx or m.xx <= 0 or m.xx != m.yy or dx != dy or dx <= 0:
        return None
    s = m.xx * dx
    if frac and abs(s - math.floor(s + 0.5)) <= 1e-6:
        return None
    return s, m.x0 * dx, m.y0 * dy


def _sx(n, x):
    return (math.floor(x * n[0] + n[1] + 0.5) - n[1]) / n[0]


def _sy(n, y):
    return (math.floor(y * n[0] + n[2] + 0.5) - n[2]) / n[0]


def _slen(n, v):
    if v == 0:
        return 0.0
    return math.copysign(max(1.0, math.floor(abs(v) * n[0] + 0.5)) / n[0], v)


def _srect(n, x, y, w, h):
    """a rect's edges on device pixel edges; a side that had a length keeps one pixel"""
    x0, x1, y0, y1 = _sx(n, x), _sx(n, x + w), _sy(n, y), _sy(n, y + h)
    if w > 0 and x1 - x0 < 0.5 / n[0]:
        x1 = x0 + 1 / n[0]
    if h > 0 and y1 - y0 < 0.5 / n[0]:
        y1 = y0 + 1 / n[0]
    return x0, y0, x1 - x0, y1 - y0


def dev_scale(cr):
    """device px per logical px (x): the context's matrix times its target's device scale"""
    return math.hypot(*cr.user_to_device_distance(1, 0)) * _tscale(cr)[0]


def snap_x(cr, x):
    """the nearest x on a device pixel edge"""
    n = _snap(cr)
    return _sx(n, x) if n else x


def snap_y(cr, y):
    n = _snap(cr)
    return _sy(n, y) if n else y


def snap_len(cr, v):
    """the nearest length that is a whole number of device pixels, at least one for a
    length that is not 0 (its sign kept)"""
    n = _snap(cr)
    return _slen(n, v) if n else v


def rrect(cr, x, y, w, h, r):
    """a rounded rectangle path; r = [tl, tr, br, bl] or a number"""
    if not isinstance(r, (list, tuple)):
        r = [r] * 4
    tl, tr, br, bl = [max(0.0, min(v, w / 2, h / 2)) if w > 0 and h > 0 else 0 for v in r]
    cr.new_sub_path()
    cr.move_to(x + tl, y)
    cr.line_to(x + w - tr, y)
    if tr: cr.arc(x + w - tr, y + tr, tr, -math.pi / 2, 0)
    cr.line_to(x + w, y + h - br)
    if br: cr.arc(x + w - br, y + h - br, br, 0, math.pi / 2)
    cr.line_to(x + bl, y + h)
    if bl: cr.arc(x + bl, y + h - bl, bl, math.pi / 2, math.pi)
    cr.line_to(x, y + tl)
    if tl: cr.arc(x + tl, y + tl, tl, math.pi, 1.5 * math.pi)
    cr.close_path()


def _grow(r, d):
    return [max(0.0, v + d) if v > 0 else 0.0 for v in r]


def box(cr, x, y, w, h, radius="0", bg=None, shadow=None, bd=None):
    """a CSS element: outer shadows, background, inset shadows, border. Nothing
    for w <= 0 or h <= 0, as in C. The caller's line width, cap and dash stay."""
    if w <= 0 or h <= 0:
        return
    n = _snap(cr, frac=True)
    if n:
        x, y, w, h = _srect(n, x, y, w, h)
    r = radii(radius, w, h) if not isinstance(radius, list) else radius
    sh = shadows(shadow)
    if n:                                             # offsets and spreads in whole device pixels
        sh = [(i, _slen(n, dx), _slen(n, dy), _slen(n, sp), col) for i, dx, dy, sp, col in sh]
    for inset, dx, dy, sp, col in reversed(sh):          # outer: below, last first
        if inset or not col:
            continue
        cr.set_source_rgba(*col)
        rrect(cr, x + dx - sp, y + dy - sp, w + 2 * sp, h + 2 * sp, _grow(r, sp))
        cr.fill()
    c = color(bg) if isinstance(bg, str) else bg
    if c:
        cr.set_source_rgba(*c)
        rrect(cr, x, y, w, h, r)
        cr.fill()
    ins = [s for s in sh if s[0] and s[4]]
    if ins:
        cr.save()
        rrect(cr, x, y, w, h, r)
        cr.clip()
        for how, dx, dy, sp, col in reversed(ins):
            if how == 2:
                continue
            cr.set_source_rgba(*col)
            cr.set_fill_rule(cairo.FILL_RULE_EVEN_ODD)
            rrect(cr, x - 50, y - 50, w + 100, h + 100, 0)
            rrect(cr, x + dx + sp, y + dy + sp, w - 2 * sp, h - 2 * sp, _grow(r, -sp))
            cr.fill()
        cr.restore()
        for how, _, _, sp, col in reversed(ins):
            if how == 2:
                cr.set_source_rgba(*col)
                _pencil.outline(cr, x, y, w, h, r, sp)
    b = border(bd) if isinstance(bd, str) else bd
    if b and b[2]:
        bw, style, col = b
        cr.save()                                         # the caller's line state stays
        cr.set_source_rgba(*col)
        if n:
            bw = _slen(n, bw)
        if style == "pencil":
            _pencil.outline(cr, x, y, w, h, r, bw)
        elif style == "double":
            t = _slen(n, bw / 3) if n else max(1.0, round(bw / 3))
            for inset in (0, bw - t):
                cr.set_line_width(t)
                rrect(cr, x + inset + t / 2, y + inset + t / 2, w - 2 * inset - t, h - 2 * inset - t, _grow(r, -inset - t / 2))
                cr.stroke()
        else:
            cr.set_line_width(bw)
            _dash(cr, style, bw)
            rrect(cr, x + bw / 2, y + bw / 2, w - bw, h - bw, _grow(r, -bw / 2))
            cr.stroke()
        cr.restore()


def _dash(cr, style, w):
    if style == "dashed":
        cr.set_dash([3 * w, 3 * w])
    elif style == "dotted":
        cr.set_line_cap(cairo.LINE_CAP_ROUND)
        cr.set_dash([0, 2 * w + 1])
    else:
        cr.set_line_cap(cairo.LINE_CAP_BUTT)
        cr.set_dash([])


def rule(cr, x, y, w, bd):
    """a border-bottom whose lower edge is at y (the element's bottom). "wavy" is a squiggle
    drawn by hand around the rule's middle, up to 3.5 x its thickness to each side, "pencil" a
    line drawn without a ruler (ui_hline in C). The
    caller's line width, cap and dash stay."""
    b = border(bd) if isinstance(bd, str) else bd
    if not b or not b[2]:
        return
    bw, style, col = b
    cr.set_source_rgba(*col)
    n = _snap(cr, frac=True)
    if n:                                             # whole device pixels thick, on pixel edges
        x1 = _sx(n, x + w)
        x, y, bw = _sx(n, x), _sy(n, y), _slen(n, bw)
        w = max(x1 - x, 1 / n[0]) if w > 0 else w
    if style == "double":
        t = _slen(n, bw / 3) if n else max(1.0, round(bw / 3))
        cr.rectangle(x, y - bw, w, t)
        cr.rectangle(x, y - t, w, t)
        cr.fill()
        return
    if style == "solid":
        cr.rectangle(x, y - bw, w, bw)
        cr.fill()
        return
    if style in ("wavy", "pencil"):
        draw = _pencil.squiggle if style == "wavy" else _pencil.line
        if w > 0:
            draw(cr, x, y - bw / 2, w, bw)
        return
    cr.save()
    cr.set_line_width(bw)
    _dash(cr, style, bw)
    cr.move_to(x + (bw / 2 if style == "dotted" else 0), y - bw / 2)
    cr.line_to(x + w, y - bw / 2)
    cr.stroke()
    cr.restore()


def fill(cr, x, y, w, h, col):
    c = color(col) if isinstance(col, str) else col
    if c:
        n = _snap(cr, frac=True)
        if n:
            x, y, w, h = _srect(n, x, y, w, h)
        cr.set_source_rgba(*c)
        cr.rectangle(x, y, w, h)
        cr.fill()


# ---- underlays and decorations (specs/005-decorations; glassine-ui-decor.c in C) --------

# A program says what it wants the ornament for and how big; the voice answers with one of its own
# drawings, or with none, where its style is better without: the calls return False then, and the
# program leaves no room. pick chooses among the voice's drawings (any whole number, taken modulo
# how many there are): give neighbours different picks; for a surprise pick at random once and
# keep the number, so that drawing again draws the same. No program can count on a certain picture.
USES = {"accent-small": 40, "accent-medium": 64, "accent-large": 112, "fastener": 44}   # how high each is
DIVIDER_H = 24
PLACES = ("corner", "centre", "pattern")
_ROLE = ("decor-back", "decor-fill", "decor-fill-2", "decor-line", "decor-rule",
         "decor-rose", "decor-sun", "decor-leaf", "decor-sky", "decor-clay", "decor-plum", "decor-light")


def _layer(cr, stroke, p):
    cr.new_path()
    i = 0
    while i < len(p):
        op = p[i]
        if op == 2:
            cr.curve_to(*p[i + 1:i + 7])
            i += 7
        elif op == 3:
            cr.close_path()
            i += 1
        else:
            (cr.line_to if op else cr.move_to)(p[i + 1], p[i + 2])
            i += 3
    if stroke:
        cr.set_line_width(stroke)
        cr.stroke()
    else:
        cr.fill()


def _enter(cr, x, y, sx, sy):
    """canvas units at x, y, with the line state the layers need"""
    cr.save()
    cr.translate(x, y)
    cr.scale(sx, sy)
    cr.set_dash([])
    cr.set_line_cap(cairo.LINE_CAP_ROUND)
    cr.set_line_join(cairo.LINE_JOIN_ROUND)
    cr.set_fill_rule(cairo.FILL_RULE_WINDING)


def _motif(cr, v, m, x, y, sx, sy):
    _enter(cr, x, y, sx, sy)
    for role, stroke, _, p in m[3]:
        cr.set_source_rgba(*color(v["scheme"][_ROLE[role]]))
        _layer(cr, stroke, p)
    cr.restore()


def _answer(v, ask, pick):
    """the index of the voice's drawing for a request, or None"""
    got = MOTIFS[v["name"]][0][ask]
    return got[int(pick) % len(got)] if got else None


def decoration_size(v, use, pick=0):
    """(width, height) of the room the voice v's decoration takes, (0, 0) when it declines. use is one
    of USES: an accent stands beside words or fills an empty place, a fastener holds a card, half
    of it above the card's top edge. An unknown use is a KeyError."""
    h, i = USES[use], _answer(v, use, pick)
    if i is None:
        return 0, 0
    m = MOTIFS[v["name"]][1][i]
    return h * m[0] / m[1], h


def decoration(cr, v, use, x, y, pick=0):
    """the voice v's decoration for use with its top left at x, y, in the room decoration_size says.
    No text goes on it. False when the voice declines."""
    h, i = USES[use], _answer(v, use, pick)
    if i is None:
        return False
    m = MOTIFS[v["name"]][1][i]
    _motif(cr, v, m, x, y, h / m[1], h / m[1])
    return True


def _side(cr, v, m, x, y, w, leftwards):
    """one side of a divider: the line from the ornament to the end of the column, cut off there; an
    unbroken rule is stretched over it"""
    cr.save()
    cr.rectangle(x, y, w, m[1])
    cr.clip()
    if not m[2]:
        _motif(cr, v, m, x, y, w / m[0], 1)
    else:
        at = 0
        while at < w:
            _motif(cr, v, m, x + w - at - m[0] if leftwards else x + at, y, 1, 1)
            at += m[0]
    cr.restore()


def divider(cr, v, x, y, w, pick=0):
    """a break between two parts: an ornament in a line, w wide and DIVIDER_H high. False when the voice
    declines."""
    i = _answer(v, "divider", pick)
    if i is None:
        return False
    start, o, end = MOTIFS[v["name"]][1][i:i + 3]
    if w <= 0:
        return True
    side = (w - o[0]) / 2 - 8
    if side > 0:
        _side(cr, v, start, x, y, side, True)
        _side(cr, v, end, x + w - side, y, side, False)
    _motif(cr, v, o, x + (w - o[0]) / 2, y, 1, 1)
    return True


def underlay(cr, v, place, x, y, w, h, r=0, pick=0):
    """a drawing in the one faint tone the voice's text stays legible on, over the
    surface x, y, w, h with corners of radius r; place is one of PLACES: "corner" (lower
    right), "centre" or "pattern". It takes no room: draw it right after the surface's background
    (paper) and before anything on it. False when the voice declines; an unknown place is a
    ValueError."""
    if place not in PLACES:
        raise ValueError("place: %r" % (place,))
    i = _answer(v, "underlay-" + place, pick)
    if i is None:
        return False
    m = MOTIFS[v["name"]][1][i]
    x, y, w, h, r = x + 3, y + 3, w - 6, h - 6, max(0, r - 3)      # inside the surface's drawn edge
    if w <= 0 or h <= 0:
        return True
    if place == "pattern":
        size = 56
        nx, ny = max(1, int(w // size)), max(1, int(h // size))
        dx = (w - size) / (nx - 1) if nx > 1 else 0
        dy = (h - size) / (ny - 1) if ny > 1 else 0
        at = [(x + i * dx, y + j * dy) for j in range(ny) for i in range(nx)]
    elif place == "centre":
        size = min(0.8 * w, 340)
        at = [(x + (w - size) / 2, y + (h - size) / 2)]
    else:
        size = min(0.62 * w, 300)
        at = [(x + w + 28 - size, y + h + 36 - size)]
    cr.save()
    rrect(cr, x, y, w, h, r)
    cr.clip()
    cr.push_group()
    cr.set_source_rgba(*color(v["scheme"]["underlay"]))
    for how, op in ((1, cairo.OPERATOR_OVER), (-1, cairo.OPERATOR_DEST_OUT)):    # the areas, then the lines cut out
        cr.set_operator(op)
        for ax, ay in at:
            _enter(cr, ax, ay, size / m[0], size / m[1])
            for _, stroke, under, p in m[3]:
                if under == how:
                    _layer(cr, stroke, p)
            cr.restore()
    cr.pop_group_to_source()
    cr.set_operator(cairo.OPERATOR_OVER)
    cr.paint()
    cr.restore()
    return True


# ---- text -------------------------------------------------------------------------


def layout(cr, s, f, weight=None, caps=None, maxw=None, wrap=False):
    """a Pango layout for s in CSS font f; caps = (variant, case) of the design
    ('small-caps', 'lowercase') -> lower-cased small capitals; 'all-small-caps' turns
    capitals into small capitals too"""
    desc, lh = font(f, weight)
    lo = PangoCairo.create_layout(cr)
    lo.set_font_description(desc)
    variant, case = caps or ("normal", "none")
    if case == "uppercase":
        s = s.upper()
    elif case == "lowercase":
        s = s.lower()
    lo.set_text(s, -1)
    # lining figures: the web fonts of the design have them by default,
    # Alpine's EB Garamond has old-style ones ("K38o")
    al = Pango.AttrList()
    feat = {"small-caps": "lnum, smcp", "all-small-caps": "lnum, smcp, c2sc"}.get(variant, "lnum")
    al.insert(Pango.attr_font_features_new(feat))
    lo.set_attributes(al)
    if maxw is not None:
        lo.set_width(int(max(1, maxw) * Pango.SCALE))
        if wrap:
            lo.set_wrap(Pango.WrapMode.WORD_CHAR)
        else:
            lo.set_ellipsize(Pango.EllipsizeMode.END)
    return lo


def size(lo):
    _, log = lo.get_pixel_extents()
    return log.width, log.height


def baseline(lo):
    return lo.get_baseline() / Pango.SCALE


def _lh_lines(lo, f, weight, lh):
    """a CSS line-height on a layout: [(line, x offset, width, top of its baseline
    from the box top)], box height. Each line box is lh x the font size, the glyphs
    centred in it (half-leading), as a browser lays out the design's text."""
    desc, _ = font(f, weight)
    pitch = lh * desc.get_size() / Pango.SCALE
    out, it, i = [], lo.get_iter(), 0
    while True:
        _, log = it.get_line_extents()
        top, h = log.y / Pango.SCALE, log.height / Pango.SCALE
        base = it.get_baseline() / Pango.SCALE
        out.append((it.get_line_readonly(), log.x / Pango.SCALE, log.width / Pango.SCALE,
                    i * pitch + (pitch - h) / 2 + (base - top)))
        i += 1
        if not it.next_line():
            break
    return out, i * pitch


def _spaced(lo, f, weight, ls):
    """letter spacing (em) on a layout"""
    if ls:
        desc, _ = font(f, weight)
        al = lo.get_attributes() or Pango.AttrList()
        al.insert(Pango.attr_letter_spacing_new(int(ls * desc.get_size())))
        lo.set_attributes(al)
    return lo


def text(cr, s, f, x, y, col, weight=None, caps=None, align=0, maxw=None, wrap=False, ls=0.0, lh=None):
    """draws s with its top at y; align 0 left of x, 1 centred on x, 2 right of x
    (wrapped lines each on their own). ls: letter spacing in em; lh: a CSS
    line-height factor (None: the font's own). A transparent col (None,
    'transparent') draws nothing, as in C, and still measures. -> (width, height)"""
    lo = _spaced(layout(cr, s, f, weight, caps, maxw, wrap), f, weight, ls)
    c = color(col) if isinstance(col, str) else col
    if c:
        cr.set_source_rgba(*c)
    lh = lh or font(f, weight)[1]
    if lh:
        lines, h = _lh_lines(lo, f, weight, lh)
        w = max(lw for _, _, lw, _ in lines)
        for line, lx, lw, base in lines if c else ():
            cr.move_to(x - (lw / 2 if align == 1 else lw if align == 2 else 0), y + base)
            PangoCairo.show_layout_line(cr, line)
        return w, h
    w, h = size(lo)
    if maxw is not None and not wrap:
        w = min(w, maxw)
    if c:
        ox = x - (w / 2 if align == 1 else w if align == 2 else 0)
        cr.move_to(ox, y)
        PangoCairo.show_layout(cr, lo)
    return w, h


def measure(cr, s, f, weight=None, caps=None, maxw=None, wrap=False, lh=None, ls=0.0):
    """what text() with the same arguments returns, without drawing -> (width, height)"""
    lo = _spaced(layout(cr, s, f, weight, caps, maxw, wrap), f, weight, ls)
    lh = lh or font(f, weight)[1]
    if lh:
        lines, h = _lh_lines(lo, f, weight, lh)
        w = max(lw for _, _, lw, _ in lines)
        return (min(w, maxw) if maxw is not None and not wrap else w), h
    return size(lo)


def ls_em(v):
    """'.08em' -> 0.08"""
    v = str(v or "0").strip()
    return float(v[:-2]) if v.endswith("em") else 0.0


# ---- icons ------------------------------------------------------------------------
# the design's Material Symbols names -> icon-theme names (glassine-mono first, then
# Adwaita's symbolic set), as the shell draws its icons
ICONS = {
    "wifi": ["network-wireless-signal-excellent-symbolic"],
    "wifi_off": ["network-wireless-offline-symbolic", "network-wireless-disabled-symbolic"],
    "network_wifi_1_bar": ["network-wireless-signal-weak-symbolic"],
    "network_wifi_2_bar": ["network-wireless-signal-ok-symbolic"],
    "network_wifi_3_bar": ["network-wireless-signal-good-symbolic"],
    "signal_wifi_4_bar": ["network-wireless-signal-excellent-symbolic"],
    "bluetooth": ["bluetooth-symbolic", "bluetooth-active-symbolic"],
    "volume_up": ["audio-volume-high-symbolic"],
    "volume_off": ["audio-volume-muted-symbolic"],
    "light_mode": ["display-brightness-symbolic", "weather-clear-symbolic"],
    "contrast": ["preferences-desktop-display-symbolic", "video-display-symbolic", "display-brightness-symbolic"],
    "battery_5_bar": ["battery-good-symbolic", "battery-level-70-symbolic"],
    "keyboard": ["input-keyboard-symbolic"],
    "palette": ["applications-graphics-symbolic", "preferences-desktop-appearance-symbolic", "color-select-symbolic"],
    "schedule": ["preferences-system-time-symbolic", "alarm-symbolic"],
    "hard_drive": ["drive-harddisk-symbolic"],
    "info": ["help-about-symbolic", "dialog-information-symbolic"],
    "chevron_left": ["go-previous-symbolic", "pan-start-symbolic"],
    "chevron_right": ["go-next-symbolic", "pan-end-symbolic"],
    "refresh": ["view-refresh-symbolic"],
    "add": ["list-add-symbolic"],
    "remove": ["list-remove-symbolic"],
    "lock": ["changes-prevent-symbolic", "system-lock-screen-symbolic"],
    "delete": ["user-trash-symbolic", "edit-delete-symbolic"],
    "headphones": ["audio-headphones-symbolic"],
    "headset": ["audio-headset-symbolic", "audio-headphones-symbolic"],
    "speaker": ["audio-speakers-symbolic"],
    "smartphone": ["phone-symbolic", "phone-apple-iphone-symbolic"],
    "draw": ["input-tablet-symbolic"],
    "mouse": ["input-mouse-symbolic"],
    "gamepad": ["input-gaming-symbolic"],
    "computer": ["computer-symbolic"],
    "devices": ["bluetooth-symbolic"],
    "close": ["window-close-symbolic"],
    "expand_more": ["pan-down-symbolic", "go-down-symbolic"],
    "expand_less": ["pan-up-symbolic", "go-up-symbolic"],
    "unfold_more": ["view-more-symbolic", "pan-down-symbolic"],
    # the More tab, Packages (t14-t18)
    "more_vert": ["view-more-symbolic", "open-menu-symbolic"],
    "deployed_code": ["package-x-generic-symbolic", "system-software-install-symbolic"],
    "search": ["system-search-symbolic", "edit-find-symbolic"],
    "check": ["object-select-symbolic", "emblem-ok-symbolic"],
    "check_circle": ["object-select-symbolic", "emblem-ok-symbolic"],
    "pending": ["view-more-horizontal-symbolic", "content-loading-symbolic"],
    "error": ["dialog-error-symbolic"],
    "warning": ["dialog-warning-symbolic"],
    "download": ["folder-download-symbolic", "document-save-symbolic"],
    "restart_alt": ["view-refresh-symbolic", "system-reboot-symbolic"],
    "update": ["software-update-available-symbolic", "view-refresh-symbolic"],
    "history": ["document-open-recent-symbolic"],
    "backspace": ["edit-clear-symbolic"],
    "keyboard_hide": ["input-keyboard-symbolic"],
    # Apps: the app rows' category icons, the Responsiveness zones
    "apps": ["view-app-grid-symbolic", "application-x-executable-symbolic"],
    "public": ["web-browser-symbolic", "applications-internet-symbolic"],
    "terminal": ["utilities-terminal-symbolic"],
    "mail": ["mail-unread-symbolic", "mail-send-symbolic"],
    "calendar_month": ["x-office-calendar-symbolic"],
    "folder": ["folder-symbolic"],
    "table_chart": ["x-office-spreadsheet-symbolic"],
    "description": ["x-office-document-symbolic"],
    "nights_stay": ["weather-clear-night-symbolic"],
    "language": ["globe-symbolic", "applications-internet-symbolic", "web-browser-symbolic"],
    "map": ["find-location-symbolic", "mark-location-symbolic"],
    "terrain": ["find-location-symbolic", "mark-location-symbolic"],
    "chess": ["applications-games-symbolic", "input-gaming-symbolic"],
    "sports_esports": ["applications-games-symbolic", "input-gaming-symbolic"],
    "school": ["accessories-dictionary-symbolic", "applications-science-symbolic"],
    "science": ["applications-science-symbolic"],
    "menu_book": ["accessories-dictionary-symbolic", "x-office-document-symbolic"],
    "music_note": ["audio-x-generic-symbolic"],
    "movie": ["video-x-generic-symbolic"],
    "edit_note": ["accessories-text-editor-symbolic", "document-edit-symbolic"],
    "code": ["applications-engineering-symbolic", "text-x-script-symbolic"],
    "storefront": ["system-software-install-symbolic"],
    "settings": ["emblem-system-symbolic", "preferences-system-symbolic"],
    "build": ["applications-utilities-symbolic", "preferences-other-symbolic"],
    "quiz": ["dialog-question-symbolic", "help-browser-symbolic"],
    "texture": ["image-x-generic-symbolic"],
    "bolt": ["weather-storm-symbolic", "media-seek-forward-symbolic"],
    # Gestures
    "swipe": ["input-touchpad-symbolic", "input-tablet-symbolic"],
    "swipe_up": ["go-up-symbolic", "pan-up-symbolic"],
    "swipe_down": ["go-down-symbolic", "pan-down-symbolic"],
    "swipe_left": ["go-previous-symbolic", "pan-start-symbolic"],
    "swipe_right": ["go-next-symbolic", "pan-end-symbolic"],
    # the first-run setup
    "arrow_forward": ["go-next-symbolic", "pan-end-symbolic"],
    "arrow_back": ["go-previous-symbolic", "pan-start-symbolic"],
    "accessibility_new": ["preferences-desktop-accessibility-symbolic", "org.gnome.Settings-accessibility-symbolic"],
    "location_on": ["mark-location-symbolic", "find-location-symbolic"],
    "wifi_find": ["network-wireless-acquiring-symbolic", "network-wireless-symbolic"],
    "network_wifi": ["network-wireless-signal-excellent-symbolic"],
    "translate": ["preferences-desktop-locale-symbolic", "globe-symbolic"],
    "person": ["avatar-default-symbolic", "system-users-symbolic"],
    "touch_app": ["input-touchpad-symbolic", "input-tablet-symbolic"],
    "stylus_note": ["input-tablet-symbolic", "document-edit-symbolic"],
    "edit_document": ["document-edit-symbolic", "accessories-text-editor-symbolic"],
    "sync": ["emblem-synchronizing-symbolic", "view-refresh-symbolic"],
    "android": ["phone-symbolic", "computer-symbolic"],
    "inventory_2": ["package-x-generic-symbolic"],
    "package_2": ["application-x-addon-symbolic", "package-x-generic-symbolic"],
    "help": ["help-about-symbolic", "dialog-question-symbolic"],
    "key": ["dialog-password-symbolic", "changes-prevent-symbolic"],
    "visibility": ["view-reveal-symbolic"],
    "visibility_off": ["view-conceal-symbolic"],
    # Home (GlassineOS/home): the header, the app widgets, Arrange, the sheets
    "star": ["starred-symbolic"],
    "star_outline": ["non-starred-symbolic"],
    "dashboard_customize": ["view-grid-symbolic", "view-app-grid-symbolic"],
    "play_arrow": ["media-playback-start-symbolic"],
    "tune": ["preferences-other-symbolic", "emblem-system-symbolic"],
    "height": ["view-continuous-symbolic", "pan-down-symbolic"],
    "open_in_full": ["view-fullscreen-symbolic"],
    "close_fullscreen": ["view-restore-symbolic"],
    "swap_horiz": ["object-flip-horizontal-symbolic", "media-playlist-repeat-symbolic"],
    "swap_vert": ["object-flip-vertical-symbolic", "media-playlist-repeat-symbolic"],
    "sync_alt": ["media-playlist-repeat-symbolic", "emblem-synchronizing-symbolic"],
    "widgets": ["view-grid-symbolic", "view-app-grid-symbolic"],
    "add_to_queue": ["tab-new-symbolic", "list-add-symbolic"],
    "splitscreen": ["view-dual-symbolic", "view-paged-symbolic"],
    "radio_button_checked": ["radio-checked-symbolic", "object-select-symbolic"],
    "radio_button_unchecked": ["radio-symbolic"],
    "category": ["view-app-grid-symbolic", "view-grid-symbolic"],
    "system_update": ["software-update-available-symbolic", "view-refresh-symbolic"],
    "photo": ["image-x-generic-symbolic", "camera-photo-symbolic"],
    "image": ["image-x-generic-symbolic", "insert-image-symbolic"],
    "auto_stories": ["accessories-dictionary-symbolic", "x-office-document-symbolic"],
    "dark_mode": ["weather-clear-night-symbolic"],
    "landscape": ["image-x-generic-symbolic"],
}
# symbolic icons fill ~7/8 of their box, Material glyphs less: scale to the
# design's visual size (chevrons are the smallest there)
ISCALE = {"chevron_left": .62, "chevron_right": .62, "expand_more": .62, "expand_less": .62, "add": .72, "remove": .72, "refresh": .8}
_theme = None
_icons = {}


def _gtk():
    """the Gtk of the program: the version already loaded (3 or 4), else 4, else 3. Only
    icons need it; a render without any toolkit display still works"""
    import sys
    g = sys.modules.get("gi.repository.Gtk")
    if g is None:
        for v in ("4.0", "3.0"):
            try:
                gi.require_version("Gtk", v)
                from gi.repository import Gtk as g
                break
            except (ValueError, ImportError):
                g = None
    return g


def _icon_theme():
    global _theme
    if _theme is None:
        Gtk = _gtk()
        from gi.repository import Gdk
        v4 = Gtk.get_major_version() >= 4
        disp = Gdk.Display.get_default()
        try:
            if disp is not None:
                _theme = Gtk.IconTheme.get_for_display(disp) if v4 else Gtk.IconTheme.get_default()
        except Exception:
            _theme = None
        if _theme is None:                   # no display (offscreen renders)
            _theme = Gtk.IconTheme.new()
            if v4:
                # (GTK 3 falls back to Adwaita for a theme that is not installed, GTK 4 to its own few icons)
                there = any(os.path.isdir(os.path.join(d, "glassine-mono")) for d in _theme.get_search_path())
                _theme.set_theme_name("glassine-mono" if there else "Adwaita")
            else:
                _theme.set_custom_theme("glassine-mono")
    return _theme


def _lookup(th, cand, n):
    """(file name, a pixbuf loader or None) of an icon at n px, in either Gtk"""
    Gtk = _gtk()
    if Gtk.get_major_version() >= 4:
        if not th.has_icon(cand):               # (GTK 4 answers a missing icon with a picture of one)
            return None, None
        info = th.lookup_icon(cand, None, n, 1, Gtk.TextDirection.NONE, 0)
        f = info.get_file() if info else None
        fn = (f.get_path() or f.get_uri()) if f else None     # (GTK's own icons are in a resource: no path)
        return fn, (lambda: _load(f, n)) if fn else None
    info = th.lookup_icon(cand, n, Gtk.IconLookupFlags.FORCE_SIZE)
    fn = info.get_filename() if info else None
    return fn, (info.load_icon if fn else None)


def _load(f, n):
    """the pixbuf of a Gio.File (a file or a resource) at n px"""
    from gi.repository import GdkPixbuf
    return GdkPixbuf.Pixbuf.new_from_stream_at_scale(f.read(None), n, n, True, None)


def _icon_surface(name, sz, scale):
    """an icon's image at sz logical px (device scale applied), from its SVG
    (librsvg) or else its pixbuf; no display needed"""
    key = (name, sz, scale)
    if key in _icons:
        return _icons[key]
    surf = None
    th = _icon_theme()
    n = int(round(sz * scale))
    for cand in ICONS.get(name, [name]):
        fn, load = _lookup(th, cand, n)
        if not fn:
            continue
        surf = _svg(fn, n) if fn.endswith(".svg") else None
        if surf is None:
            try:
                surf = _pixbuf(load(), n)
            except Exception:
                surf = None
        if surf is not None:
            surf.set_device_scale(scale, scale)
            break
    _icons[key] = surf
    return surf


def _svg(fn, n):
    try:
        gi.require_version("Rsvg", "2.0")
        from gi.repository import Rsvg
        h = Rsvg.Handle.new_from_file(fn)
    except Exception:
        return None
    s = cairo.ImageSurface(cairo.FORMAT_ARGB32, n, n)
    cr = cairo.Context(s)
    vp = Rsvg.Rectangle()
    vp.x, vp.y, vp.width, vp.height = 0, 0, n, n
    try:
        h.render_document(cr, vp)
    except Exception:
        return None
    return s


def _pixbuf(pb, n):
    """a GdkPixbuf -> a cairo surface holding its alpha (icons are drawn as masks)"""
    pb = pb.scale_simple(n, n, 2) if pb.get_width() != n else pb
    if not pb.get_has_alpha():
        pb = pb.add_alpha(False, 0, 0, 0)
    w, h, rs = pb.get_width(), pb.get_height(), pb.get_rowstride()
    px_ = pb.get_pixels()
    s = cairo.ImageSurface(cairo.FORMAT_A8, w, h)
    stride = s.get_stride()
    buf = bytearray(stride * h)
    for y in range(h):
        row = y * rs
        for x in range(w):
            buf[y * stride + x] = px_[row + x * 4 + 3]
    s2 = cairo.ImageSurface.create_for_data(buf, cairo.FORMAT_A8, w, h, stride)
    s.flush()
    cr = cairo.Context(s)
    cr.set_source_surface(s2, 0, 0)
    cr.set_operator(cairo.OPERATOR_SOURCE)
    cr.paint()
    return s


RINGED = ("check_circle", "pending", "error", "radio_button_unchecked")          # Material's circled glyphs: a ring + the glyph at 60 %


def icon(cr, name, sz, cx, cy, col, scale=2):
    """a one-colour icon (its alpha as a mask) centred on cx,cy; -> is there such
    an icon? A transparent col (None, 'transparent') draws nothing, as in C."""
    c = color(col) if isinstance(col, str) else col
    if name in ("arrow_forward", "arrow_back"):     # Material's arrows (the themes only have chevrons)
        if not c:
            return True
        cr.save()                                     # the caller's line state stays
        cr.set_source_rgba(*c)
        d = 1 if name == "arrow_forward" else -1
        h = sz * 0.31
        cr.set_line_width(max(1.5, sz / 11))
        cr.set_line_cap(cairo.LINE_CAP_SQUARE)
        cr.set_line_join(cairo.LINE_JOIN_MITER)
        cr.move_to(cx - d * h, cy)
        cr.line_to(cx + d * h, cy)
        cr.move_to(cx + d * (h - sz * 0.27), cy - sz * 0.27)
        cr.line_to(cx + d * h, cy)
        cr.line_to(cx + d * (h - sz * 0.27), cy + sz * 0.27)
        cr.stroke()
        cr.restore()
        return True
    if name in RINGED:
        if c:
            cr.save()
            cr.set_source_rgba(*c)
            cr.set_line_width(max(1.5, sz / 12))
            cr.new_sub_path()
            cr.arc(cx, cy, sz * 0.40, 0, 6.2832)
            cr.stroke()
            cr.restore()
            cr.set_source_rgba(*c)                        # the "!" below
        if name == "radio_button_unchecked" or (name == "error" and not c):
            return True
        if name == "error":                      # Material's error: a ring with "!"
            w = max(1.5, sz / 11)
            cr.rectangle(cx - w / 2, cy - sz * 0.22, w, sz * 0.27)
            cr.rectangle(cx - w / 2, cy + sz * 0.12, w, w)
            cr.fill()
            return True
        sz, name = sz * 0.6, ("check" if name == "check_circle" else name)
    sz = round(sz * ISCALE.get(name, .86))
    n = _snap(cr, frac=True)
    if n:                                             # at the device resolution, on whole device pixels
        ds = _tscale(cr)[0]
        s = _icon_surface(name, max(1, int(math.floor(sz * n[0] + 0.5))) / ds, ds)
        if not s:
            return False
        if c:
            cr.save()
            dx, dy = cr.user_to_device(cx - sz / 2, cy - sz / 2)
            cr.identity_matrix()
            cr.set_source_rgba(*c)
            cr.mask_surface(s, math.floor(dx * ds + 0.5) / ds, math.floor(dy * ds + 0.5) / ds)
            cr.restore()
        return True
    s = _icon_surface(name, sz, scale)
    if not s:
        return False
    if c:
        cr.set_source_rgba(*c)
        cr.mask_surface(s, cx - sz / 2, cy - sz / 2)
    return True
