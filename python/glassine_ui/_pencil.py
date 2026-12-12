"""Fills a voice's hand-drawn lines (_hand) on a cairo context.

libglassine-ui draws them when it is there: the same lines, some twenty times faster than Python,
each worked out once and kept. Without it, or when it can't be called on this pycairo, _hand's
lines are drawn from here, and kept as well. Both give the same pixels.

The library is this checkout's out/libglassine-ui.so.1 if there is one, else the installed
libglassine-ui.so.1; GLASSINE_UI_LIB names another file, and an empty one means Python only."""
# SPDX-License-Identifier: GPL-2.0-or-later
import array
import ctypes
import functools
import os

import cairo

from . import _hand

_D, _U32, _PTR = ctypes.c_double, ctypes.c_uint32, ctypes.c_void_p
_R4 = _D * 4


def _cairo_t(cr):
    """the cairo_t of a pycairo context: its struct (py3cairo.h, public: what PycairoContext_GET
    reads) is the object's head and then the pointer"""
    return _PTR.from_address(id(cr) + object.__basicsize__).value


def _load():
    """the library with the four calls of src/glassine-ui-hand.h, or None"""
    name = os.environ.get("GLASSINE_UI_LIB")
    if name is None:
        here = os.path.dirname(os.path.abspath(__file__))
        built = os.path.join(here, "..", "..", "out", "libglassine-ui.so.1")
        name = built if os.path.exists(built) else "libglassine-ui.so.1"
    if not name:
        return None
    try:
        lib = ctypes.CDLL(name)
        for f, args in (("ui_hand_outline", [_PTR, _D, _D, _D, _D, _R4, _D, _U32]),
                        ("ui_hand_line", [_PTR, _D, _D, _D, _D, _U32]),
                        ("ui_hand_squiggle", [_PTR, _D, _D, _D, _D, _U32])):
            getattr(lib, f).argtypes = args
            getattr(lib, f).restype = None
        # is the pointer where pycairo's header says? Asked of the cairo the library draws with
        lib.cairo_get_line_width.argtypes = [_PTR]
        lib.cairo_get_line_width.restype = _D
        cr = cairo.Context(cairo.ImageSurface(cairo.FORMAT_A8, 1, 1))
        for w in (3.25, 7.5):
            cr.set_line_width(w)
            if lib.cairo_get_line_width(_cairo_t(cr)) != w:
                return None
        return lib
    except (OSError, AttributeError):
        return None


@functools.lru_cache(maxsize=None)
def _native():
    """the library, looked for when the first line is drawn: the other voices never need it"""
    return _load()


@functools.lru_cache(maxsize=256)
def _kept(kind, *args):
    """_hand's polygons at height 0, each as [x, y, x, y ...]"""
    return [array.array("d", (v for p in poly for v in p)) for poly in getattr(_hand, kind)(*args)]


def _fill(cr, y, polys):
    cr.new_path()
    for p in polys:
        it = iter(p)
        move = cr.move_to
        for px, py in zip(it, it):
            move(px, y + py)
            move = cr.line_to
        cr.close_path()
    cr.save()
    cr.set_fill_rule(cairo.FILL_RULE_WINDING)
    cr.fill()
    cr.restore()


def outline(cr, x, y, w, h, r, lw):
    """a box drawn round, lw inside its edge, with the context's source: r = [tl, tr, br, bl]"""
    seed, lib = _hand.seed(x, w, h), _native()
    if lib:
        lib.ui_hand_outline(_cairo_t(cr), x, y, w, h, _R4(*r), lw, seed)
    else:
        _fill(cr, y, _kept("outline", x, 0.0, w, h, tuple(r), lw, seed))


def line(cr, x, y, w, lw):
    """a straight line drawn without a ruler, its middle at y"""
    seed, lib = _hand.seed(x, w, lw), _native()
    if lib:
        lib.ui_hand_line(_cairo_t(cr), x, y, w, lw, seed)
    elif w > 0:
        _fill(cr, y, _kept("line", x, 0.0, w, lw, seed))


def squiggle(cr, x, y, w, lw):
    """a squiggle around y"""
    seed, lib = _hand.seed(x, w, lw), _native()
    if lib:
        lib.ui_hand_squiggle(_cairo_t(cr), x, y, w, lw, seed)
    elif w > 0 and lw > 0:
        _fill(cr, y, _kept("squiggle", x, 0.0, w, lw, seed))
