"""glassine_ui.ink: a program's own pen ink areas (glassine_ink_v1, GlassineOS/protocols).

On a GlassineOS device the panel engine draws the pen's stroke itself, only inside the ink
areas a window announces. GTK 3 programs get that from the session's GTK module (shell spec
003); GTK 4 has no modules, so a GTK 4 program says it itself:

    areas = ink.Areas(window)          # a Gtk.Window
    areas.add(canvas)                  # the pen draws on this widget (its visible part)

The protocol's objects live on the toolkit's own Wayland connection with a private event
queue of their own, so the toolkit's dispatching never sees them. Nothing here does
anything, or raises, without a Wayland display, without a compositor that offers
glassine_ink_manager_v1, or without the Wayland parts of GTK 4. libwayland-client through
ctypes is all it needs; spec 008.

    ink.Ink(wl_display)            the connection (python objects for tests); ink.for_window(w)
    ink.Surface                    one wl_surface's ink object: set_areas, set_content
GLASSINE_INK_LOG=1 logs what is sent.
"""
# SPDX-License-Identifier: GPL-2.0-or-later
import ctypes
import os
import sys

MANAGER = b"glassine_ink_manager_v1"
VERSION = 4                     # the highest this client speaks (4: set_content)
CONTENT = {"none": 0, "page": 1, "motion": 2}
SET_CONTENT_SINCE = 4


def log(*a):
    if os.environ.get("GLASSINE_INK_LOG") == "1":
        print("glassine-ink:", *a, file=sys.stderr, flush=True)


# ---- libwayland-client through ctypes -------------------------------------------------

class _Iface(ctypes.Structure):
    pass


class _Msg(ctypes.Structure):
    _fields_ = [("name", ctypes.c_char_p), ("signature", ctypes.c_char_p),
                ("types", ctypes.POINTER(ctypes.POINTER(_Iface)))]


_Iface._fields_ = [("name", ctypes.c_char_p), ("version", ctypes.c_int),
                   ("method_count", ctypes.c_int), ("methods", ctypes.POINTER(_Msg)),
                   ("event_count", ctypes.c_int), ("events", ctypes.POINTER(_Msg))]

_keep = []                      # the strings and arrays the interface tables point into
_wl = None


def _lib():
    global _wl
    if _wl is None:
        lib = ctypes.CDLL("libwayland-client.so.0")
        v = ctypes.c_void_p
        lib.wl_display_create_queue.restype = v
        lib.wl_display_create_queue.argtypes = [v]
        lib.wl_proxy_create_wrapper.restype = v
        lib.wl_proxy_create_wrapper.argtypes = [v]
        lib.wl_proxy_wrapper_destroy.argtypes = [v]
        lib.wl_proxy_set_queue.argtypes = [v, v]
        lib.wl_proxy_get_version.restype = ctypes.c_uint32
        lib.wl_proxy_get_version.argtypes = [v]
        lib.wl_proxy_marshal_flags.restype = v        # (variadic: every argument typed at the call)
        lib.wl_display_roundtrip_queue.argtypes = [v, v]
        lib.wl_display_flush.argtypes = [v]
        lib.wl_event_queue_destroy.argtypes = [v]
        lib.wl_proxy_add_listener.argtypes = [v, v, v]
        lib.wl_proxy_destroy.argtypes = [v]
        _wl = lib
    return _wl


def _builtin(name):
    return _Iface.in_dll(_lib(), name)


def _make_iface(name, version, methods):
    """an interface table for a protocol object with requests and no events. methods:
    [(name, signature, [the _Iface of each object/new_id argument, None for the others])]"""
    msgs = (_Msg * max(1, len(methods)))()
    for i, (mname, sig, targets) in enumerate(methods):
        types = (ctypes.POINTER(_Iface) * max(1, len(targets)))()
        for j, t in enumerate(targets):
            if t is not None:
                types[j] = ctypes.pointer(t)
        _keep.append(types)
        msgs[i].name = mname.encode()
        msgs[i].signature = sig.encode()
        msgs[i].types = types
    it = _Iface()
    it.name = name.encode()
    it.version = version
    it.method_count = len(methods)
    it.methods = msgs
    it.event_count = 0
    _keep.extend([msgs, it])
    return it


_ifaces = {}


def interfaces():
    """the glassine_ink_v1 interface tables (built once), by name. The opcodes are the
    requests' order in the protocol XML (the host test compares them with it); only the
    requests this client sends carry their argument types"""
    if _ifaces:
        return _ifaces
    surface = _make_iface("glassine_ink_surface_v1", VERSION, [
        ("destroy", "", []),
        ("set_areas", "?o", [_builtin("wl_region_interface")]),
        ("set_brush", "2uufff", [None] * 5),
        ("set_brush_object", "3u?off", [None] * 4),
        ("set_content", "4u", [None]),
    ])
    manager = _make_iface(MANAGER.decode(), VERSION, [
        ("destroy", "", []),
        ("get_ink_surface", "no", [surface, _builtin("wl_surface_interface")]),
        ("create_brush", "3n", [None]),
    ])
    _ifaces.update(manager=manager, surface=surface)
    return _ifaces


def _addr(it):
    return ctypes.c_void_p(ctypes.addressof(it))


def _marshal(proxy, opcode, iface, version, flags, *args):
    """wl_proxy_marshal_flags with the arguments as given (ctypes values)"""
    lib = _lib()
    return lib.wl_proxy_marshal_flags(ctypes.c_void_p(proxy), ctypes.c_uint32(opcode),
                                      _addr(iface) if iface is not None else ctypes.c_void_p(0),
                                      ctypes.c_uint32(version), ctypes.c_uint32(flags), *args)


DESTROY = 1                     # WL_MARSHAL_FLAG_DESTROY
_GLOBAL = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_uint32)
_REMOVE = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32)


class Ink:
    """the protocol on one wl_display (a pointer: the toolkit's own connection)"""

    def __init__(self, wl_display):
        self.ok = False
        self.display = wl_display
        self.version = 0
        lib = _lib()
        ifs = interfaces()
        queue = lib.wl_display_create_queue(wl_display)
        wrap = lib.wl_proxy_create_wrapper(wl_display)
        lib.wl_proxy_set_queue(wrap, queue)
        found = {}

        def on_global(data, reg, name, iface, version):
            found[iface.decode()] = (name, version)

        def on_remove(data, reg, name):
            pass
        cbs = (_GLOBAL(on_global), _REMOVE(on_remove))
        listener = (ctypes.c_void_p * 2)(*[ctypes.cast(c, ctypes.c_void_p) for c in cbs])
        reg = _marshal(wrap, 1, _builtin("wl_registry_interface"), 1, 0, ctypes.c_void_p(0))   # wl_display.get_registry
        lib.wl_proxy_add_listener(reg, ctypes.cast(listener, ctypes.c_void_p), None)
        lib.wl_display_roundtrip_queue(wl_display, queue)
        self.queue = queue
        mgr = found.get(MANAGER.decode())
        comp = found.get("wl_compositor")
        if mgr and comp:
            v = min(mgr[1], VERSION)
            self.version = v
            self.mgr = _marshal(reg, 0, ifs["manager"], v, 0, ctypes.c_uint32(mgr[0]),
                                MANAGER, ctypes.c_uint32(v), ctypes.c_void_p(0))
            self.comp = _marshal(reg, 0, _builtin("wl_compositor_interface"), 1, 0, ctypes.c_uint32(comp[0]),
                                 b"wl_compositor", ctypes.c_uint32(1), ctypes.c_void_p(0))
            self.ok = True
        lib.wl_proxy_destroy(reg)
        lib.wl_display_flush(wl_display)
        lib.wl_proxy_wrapper_destroy(wrap)
        if not self.ok:
            log("no glassine_ink_manager_v1: off")
            lib.wl_event_queue_destroy(queue)

    def flush(self):
        _lib().wl_display_flush(self.display)

    def surface(self, wl_surface):
        """the ink object of a wl_surface (a pointer); a second one for the same surface is a protocol error"""
        return Surface(self, wl_surface) if self.ok else None

    def region(self, rects):
        lib = _lib()
        r = _marshal(self.comp, 1, _builtin("wl_region_interface"), 1, 0, ctypes.c_void_p(0))     # create_region
        for x, y, w, h in rects:
            _marshal(r, 1, None, 1, 0, ctypes.c_int32(x), ctypes.c_int32(y), ctypes.c_int32(w), ctypes.c_int32(h))
        return r


class Surface:
    """glassine_ink_surface_v1 of one wl_surface"""

    def __init__(self, conn, wl_surface):
        self.conn = conn
        self.obj = _marshal(conn.mgr, 1, interfaces()["surface"], conn.version, 0,
                            ctypes.c_void_p(0), ctypes.c_void_p(wl_surface))
        conn.flush()

    def set_areas(self, rects):
        """rects [(x, y, w, h)] in surface coordinates; [] draws nowhere; None: back to the default"""
        if not self.obj:
            return
        if rects is None:
            _marshal(self.obj, 1, None, self.conn.version, 0, ctypes.c_void_p(0))
        else:
            r = self.conn.region(rects)
            _marshal(self.obj, 1, None, self.conn.version, 0, ctypes.c_void_p(r))
            _marshal(r, 0, None, 1, DESTROY)                   # wl_region.destroy (the region is copied)
        self.conn.flush()

    def set_content(self, kind):
        """what the next commit is: "page", "motion" or "none" (nothing before version 4)"""
        if not self.obj or self.conn.version < SET_CONTENT_SINCE:
            return False
        _marshal(self.obj, 4, None, self.conn.version, 0, ctypes.c_uint32(CONTENT[kind]))
        return True

    def close(self):
        if self.obj:
            _marshal(self.obj, 0, None, self.conn.version, DESTROY)
            self.obj = None
            self.conn.flush()


# ---- GTK 4 -------------------------------------------------------------------------------

_conns = {}                     # GdkDisplay pointer -> Ink or None (tried, not available)


def _pointer(obj):
    ctypes.pythonapi.PyCapsule_GetPointer.restype = ctypes.c_void_p
    ctypes.pythonapi.PyCapsule_GetPointer.argtypes = [ctypes.py_object, ctypes.c_char_p]
    return ctypes.pythonapi.PyCapsule_GetPointer(obj.__gpointer__, None)


def _gdk():
    lib = ctypes.CDLL("libgtk-4.so.1")
    for f in ("gdk_wayland_display_get_wl_display", "gdk_wayland_surface_get_wl_surface"):
        getattr(lib, f).restype = ctypes.c_void_p
        getattr(lib, f).argtypes = [ctypes.c_void_p]
    return lib


def for_display(gdk_display):
    """the Ink of a Gdk.Display (GTK 4), None where it is not a Wayland display with the manager"""
    try:
        if gdk_display is None or gdk_display.__gtype__.name != "GdkWaylandDisplay":
            return None
        key = _pointer(gdk_display)
        if key not in _conns:
            wl = _gdk().gdk_wayland_display_get_wl_display(key)
            c = Ink(wl) if wl else None
            _conns[key] = c if c and c.ok else None
        return _conns[key]
    except Exception as e:                    # no libgtk-4, no libwayland: not here
        log("off:", e)
        return None


class Attached:
    """a GTK 4 window's ink object: made when it is mapped, gone when it is unmapped (the
    wl_surface may be asked for one only once). Everything that talks about the window
    goes through surface(), which is None where there is no protocol"""

    def __init__(self, window):
        self.window = window
        self.surf = None
        self.conn = None
        self.title = lambda: window.get_title() or ""
        window.connect("unmap", self._unmap)

    def surface(self):
        w = self.window
        if self.surf is None and w.get_mapped():
            gs = w.get_surface()
            c = for_display(w.get_display())
            if gs is not None and c is not None:
                wl = _gdk().gdk_wayland_surface_get_wl_surface(_pointer(gs))
                if wl:
                    self.conn = c
                    self.surf = c.surface(wl)
        return self.surf

    def _unmap(self, *a):
        if self.surf:
            self.surf.close()
            self.surf = None


def attach(window):
    """the Attached of a Gtk.Window (one per window)"""
    a = getattr(window, "_glassine_ink", None)
    if a is None:
        a = window._glassine_ink = Attached(window)
    return a


class Areas:
    """the pen's ink areas of a window (spec 008 Scenario 2): the visible parts of the
    widgets added, in surface coordinates. Once a canvas has been shown, a window that shows
    none gets an empty area (no ink there); before, it is left alone (its per-app setting
    decides)."""

    def __init__(self, window):
        self.window = window
        self.widgets = []
        self.last = None            # what was sent: a list of rectangles, None: nothing yet
        self.seen = False
        self.clock = None
        self.idle = 0
        self.att = attach(window)
        window.connect("map", self._map)
        window.connect("unmap", self._unmap)
        if window.get_mapped():
            self._map(window)

    def add(self, widget):
        if widget not in self.widgets:
            self.widgets.append(widget)
            self.schedule()

    def remove(self, widget):
        if widget in self.widgets:
            self.widgets.remove(widget)
            self.schedule()

    def _map(self, w):
        clock = w.get_frame_clock()
        if clock is not None and self.clock is None:
            self.clock = clock
            self.hid = clock.connect_after("layout", lambda c: self.update())
        self.last = None
        self.schedule()

    def _unmap(self, w):
        if self.clock is not None:
            try:
                self.clock.disconnect(self.hid)
            except Exception:
                pass
            self.clock = None
        self.last = None            # (the ink object goes with the unmap)

    def schedule(self):
        """one update after the pending layout (or soon: the widget's own change)"""
        if not self.idle and self.window.get_mapped():
            from gi.repository import GLib
            self.idle = GLib.idle_add(self._idle, priority=GLib.PRIORITY_DEFAULT_IDLE)

    def _idle(self):
        self.idle = 0
        self.update()
        return False

    def rects(self):
        """the union of the visible parts: [(x, y, w, h)] ints in surface coordinates"""
        import cairo
        w = self.window
        ox, oy = w.get_surface_transform()
        region = cairo.Region()
        for wd in self.widgets:
            if not wd.get_mapped():
                continue
            r = _bounds(wd, w)
            if r is None:
                continue
            p = wd.get_parent()
            while r and p is not None and p is not w:
                pr = _bounds(p, w)
                r = _clip(r, pr) if pr else r
                p = p.get_parent()
            if r:
                region.union(cairo.RectangleInt(*[int(v) for v in r]))
        out = []
        for i in range(region.num_rectangles()):
            b = region.get_rectangle(i)
            out.append((b.x + int(round(ox)), b.y + int(round(oy)), b.width, b.height))
        return sorted(out)

    def update(self):
        rects = self.rects()
        if rects:
            self.seen = True
        elif not self.seen:
            return                  # not a canvas window (yet)
        if rects == self.last:
            return
        s = self.att.surface()
        if s is None:
            return
        s.set_areas(rects)
        self.last = rects
        log('areas "%s"' % self.att.title(), " ".join("%d,%d,%d,%d" % r for r in rects) or "none")


def _bounds(widget, root):
    """widget's rectangle in root's coordinates as (x, y, w, h) pixels (outward rounded), None if empty"""
    ok, r = widget.compute_bounds(root)
    if not ok:
        return None
    import math
    x0, y0 = math.floor(r.get_x()), math.floor(r.get_y())
    x1, y1 = math.ceil(r.get_x() + r.get_width()), math.ceil(r.get_y() + r.get_height())
    return (x0, y0, x1 - x0, y1 - y0) if x1 > x0 and y1 > y0 else None


def _clip(a, b):
    x0, y0 = max(a[0], b[0]), max(a[1], b[1])
    x1, y1 = min(a[0] + a[2], b[0] + b[2]), min(a[1] + a[3], b[1] + b[3])
    return (x0, y0, x1 - x0, y1 - y0) if x1 > x0 and y1 > y0 else None
