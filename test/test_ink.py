#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Host tests of glassine_ui.ink: the protocol client against a fake compositor that decodes
what it receives from the wire (python3 and libwayland-client alone, no display)."""
import ctypes
import os
import socket
import struct
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "python"))
from glassine_ui import ink  # noqa: E402

fails = 0


def ok(cond, what):
    global fails
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails += 1


class Fake(threading.Thread):
    """a compositor: wl_display, wl_registry with wl_compositor and (maybe) the ink manager,
    and the requests of the objects bound; .log is what happened, decoded"""

    def __init__(self, sock, manager_version=4, with_manager=True):
        super().__init__(daemon=True)
        self.s, self.log, self.obj, self.regions = sock, [], {1: "wl_display"}, {}
        self.mv, self.with_manager = manager_version, with_manager

    def send(self, oid, op, body=b""):
        self.s.sendall(struct.pack("II", oid, ((8 + len(body)) << 16) | op) + body)

    @staticmethod
    def string(b):
        n = struct.unpack_from("I", b)[0]
        return b[4:4 + n - 1].decode(), (4 + n + 3) & ~3

    def run(self):
        buf = b""
        while True:
            try:
                d = self.s.recv(65536)
            except OSError:
                return
            if not d:
                return
            buf += d
            while len(buf) >= 8:
                oid, w = struct.unpack_from("II", buf)
                size, op = w >> 16, w & 0xffff
                if len(buf) < size:
                    break
                body, buf = buf[8:size], buf[size:]
                self.handle(oid, op, body)

    def handle(self, oid, op, body):
        kind = self.obj.get(oid)
        if kind == "wl_display" and op == 0:                       # sync
            cb = struct.unpack("I", body)[0]
            self.send(cb, 0, struct.pack("I", 1))
            self.send(1, 1, struct.pack("I", cb))                  # delete_id
        elif kind == "wl_display" and op == 1:                     # get_registry
            reg = struct.unpack("I", body)[0]
            self.obj[reg] = "wl_registry"
            for name, iface, v in [(1, "wl_compositor", 4)] + ([(2, "glassine_ink_manager_v1", self.mv)] if self.with_manager else []):
                b = iface.encode() + b"\0"
                b += b"\0" * (-len(b) % 4)
                self.send(reg, 0, struct.pack("II", name, len(iface) + 1)[:4] + struct.pack("I", len(iface) + 1) + b + struct.pack("I", v))
        elif kind == "wl_registry" and op == 0:                    # bind
            name = struct.unpack_from("I", body)[0]
            iface, n = self.string(body[4:])
            ver, nid = struct.unpack_from("II", body, 4 + n)
            self.obj[nid] = iface
            self.log.append(("bind", iface, ver))
        elif kind == "wl_compositor":
            nid = struct.unpack("I", body)[0]
            if op == 0:
                self.obj[nid] = "wl_surface"
            else:
                self.obj[nid] = "wl_region"
                self.regions[nid] = []
        elif kind == "wl_region":
            if op == 1:
                self.regions[oid].append(struct.unpack("iiii", body))
        elif kind == "glassine_ink_manager_v1":
            if op == 1:
                nid, surf = struct.unpack("II", body)
                self.obj[nid] = "glassine_ink_surface_v1"
                self.log.append(("get_ink_surface", surf, self.obj.get(surf)))
            elif op == 0:
                self.log.append(("manager.destroy",))
        elif kind == "glassine_ink_surface_v1":
            if op == 1:
                rid = struct.unpack("I", body)[0]
                self.log.append(("set_areas", None if rid == 0 else sorted(self.regions[rid])))
            elif op == 4:
                self.log.append(("set_content", struct.unpack("I", body)[0]))
            elif op == 0:
                self.log.append(("destroy",))


def connect(**kw):
    a, b = socket.socketpair()
    fake = Fake(b, **kw)
    fake.start()
    lib = ink._lib()
    lib.wl_display_connect_to_fd.restype = ctypes.c_void_p
    d = lib.wl_display_connect_to_fd(a.detach())
    return fake, d


def wait(fake, n):
    for _ in range(200):
        if len(fake.log) >= n:
            return
        time.sleep(0.01)


def new_wl_surface(c):
    return ink._marshal(c.comp, 0, ink._builtin("wl_surface_interface"), 1, 0, ctypes.c_void_p(0))


fake, d = connect()
c = ink.Ink(d)
ok(c.ok and c.version == 4, "binds the manager at version 4")
wait(fake, 2)
ok(("bind", "glassine_ink_manager_v1", 4) in fake.log, "the bind names the interface and version")
ws = new_wl_surface(c)
s = c.surface(ws)
wait(fake, 3)
ok(fake.log[-1][0] == "get_ink_surface" and fake.log[-1][2] == "wl_surface", "get_ink_surface carries the wl_surface")
s.set_areas([(10, 20, 300, 400), (0, 0, 5, 5)])
wait(fake, 4)
ok(fake.log[-1] == ("set_areas", [(0, 0, 5, 5), (10, 20, 300, 400)]), "set_areas sends the region's rectangles")
s.set_areas([])
wait(fake, 5)
ok(fake.log[-1] == ("set_areas", []), "an empty list is an empty region")
s.set_areas(None)
wait(fake, 6)
ok(fake.log[-1] == ("set_areas", None), "None is the default (a null region)")
ok(s.set_content("page"), "set_content is sent at version 4")
c.flush()
wait(fake, 7)
ok(fake.log[-1] == ("set_content", 1), "page is 1")
s.set_content("motion")
c.flush()
wait(fake, 8)
ok(fake.log[-1] == ("set_content", 2), "motion is 2")
s.close()
wait(fake, 9)
ok(fake.log[-1] == ("destroy",), "close sends the destructor")
ok(s.set_content("page") is False, "nothing after close")

fake, d = connect(manager_version=3)
c = ink.Ink(d)
s = c.surface(new_wl_surface(c))
ok(c.ok and c.version == 3 and s.set_content("page") is False, "a version 3 compositor gets no content hint")

fake, d = connect(with_manager=False)
c = ink.Ink(d)
ok(not c.ok and c.surface(1) is None, "without the manager nothing happens")

# the protocol's request order (the opcodes above) against the XML, where it is at hand
for xml in (os.environ.get("GLASSINE_INK_XML"), os.path.join(ROOT, "..", "protocols", "glassine-ink-v1.xml"),
            os.path.join(ROOT, "..", "shell", "src", "wayland", "protocols", "glassine-ink-v1.xml")):
    if xml and os.path.exists(xml):
        import xml.etree.ElementTree as ET
        t = ET.parse(xml).getroot()
        for i in t.findall("interface"):
            if i.get("name") == "glassine_ink_surface_v1":
                names = [r.get("name") for r in i.findall("request")]
                if "set_content" in names:
                    ok(names.index("set_areas") == 1 and names.index("set_content") == 4, "opcodes match " + xml)
                    break
        else:
            continue
        break
sys.exit(1 if fails else 0)
