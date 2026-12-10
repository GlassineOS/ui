#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Host tests of voices/rules.json and tools/gen-rules (stdlib only):
every rule has a realisation for every toolkit with a known status, and the generated forms
(Chromium wrapper drop-in, the theme script's gsettings lines) are written, checked and safe."""
import json
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = [sys.executable, os.path.join(ROOT, "tools", "gen-rules")]
STATUS = {"verified", "assumed", "n/a", "not-installed"}
fails = 0


def ok(cond, what):
    global fails
    print(("ok   " if cond else "FAIL ") + what)
    if not cond:
        fails += 1


data = json.load(open(os.path.join(ROOT, "voices", "rules.json")))
ids = [r["id"] for r in data["rules"]]
ok(len(ids) == len(set(ids)), "rule ids are unique")
for r in data["rules"]:
    ok(all(t in r and r[t].get("status") in STATUS and "how" in r[t] for t in data["toolkits"]),
       "%s: every toolkit has a status and a how" % r["id"])
ok(all(r["rule"] for r in data["rules"]), "every rule says what it is")

with tempfile.TemporaryDirectory() as tmp:
    rf = os.path.join(tmp, "rootfs")
    os.makedirs(os.path.join(rf, "usr", "bin"))
    script = os.path.join(rf, "usr", "bin", "glassine-theme-apply")
    open(script, "w").write("#!/bin/sh\n    # >>> gen-rules\n    old\n    # <<< gen-rules\nexit 0\n")
    r = subprocess.run(GEN + ["--check", rf], capture_output=True, text=True)
    ok(r.returncode == 1 and "glassine-eink.conf" in r.stderr, "--check: missing files are out of date")
    subprocess.run(GEN + [rf], check=True, capture_output=True)
    ok(subprocess.run(GEN + ["--check", rf]).returncode == 0, "current after writing")
    s = open(script).read()
    ok("    gsk org.gnome.desktop.interface enable-animations \"false\"" in s and "old" not in s,
       "the marked lines are the gsettings, indented like the marker")
    conf = os.path.join(rf, "etc", "chromium", "glassine-eink.conf")
    out = subprocess.run(["sh", "-c", 'CHROMIUM_FLAGS="--a"; . "$1"; echo "$CHROMIUM_FLAGS"', "sh", conf],
                         capture_output=True, text=True).stdout.split()
    ok(out[0] == "--a" and "--force-prefers-reduced-motion" in out, "the drop-in appends to CHROMIUM_FLAGS")
    os.remove(conf)
    for bad in (["--chek", rf], ["--", rf], ["--check"], [], [rf, rf]):
        r = subprocess.run(GEN + bad, capture_output=True, text=True)
        ok(r.returncode == 2 and not r.stdout and not os.path.exists(conf),
           "gen-rules %s: usage, exit 2, nothing written" % (" ".join(bad).replace(rf, "ROOTFS") or "(none)"))
    # a value that could be spliced into the shell is refused
    bad = json.loads(json.dumps(data))
    bad["targets"]["gsettings"][0][2] = "false; rm -rf /"
    alt = os.path.join(tmp, "alt")
    os.makedirs(os.path.join(alt, "voices"))
    os.makedirs(os.path.join(alt, "tools"))
    json.dump(bad, open(os.path.join(alt, "voices", "rules.json"), "w"))
    import shutil
    shutil.copy(os.path.join(ROOT, "tools", "gen-rules"), os.path.join(alt, "tools", "gen-rules"))
    r = subprocess.run([sys.executable, os.path.join(alt, "tools", "gen-rules"), rf], capture_output=True, text=True)
    ok(r.returncode == 1 and "not plain" in r.stderr, "a non-plain gsettings value is refused")

print("rules: %s" % ("all passed" if not fails else "%d failed" % fails))
sys.exit(1 if fails else 0)
