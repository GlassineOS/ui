#!/bin/sh
# FR-012: the sample sheet of every element in the four voices, drawn by the C
# library (sheet.c) and by the Python module (sheet.py), compared (compare.py).
# GLASSINE_UI_LIB= : Python draws its own pencil, not the library's.
# Shots in out/test/sheet-{c,py}-VOICE.png, in the E-ink scheme; out/test/paper/ has the Paper
# scheme's, out/test/autograph/ those set in the person's font (spec 006), a font of that name
# made from DejaVu Serif (left out where that isn't a TrueType file)
set -eu
R=$(cd "$(dirname "$0")/.." && pwd)
T=$R/out/test
mkdir -p "$T/paper" "$T/autograph/home"
${CC:-cc} -O2 -Wall -I"$R/src" -o "$T/sheet" "$R/test/sheet.c" -L"$R/out" -lglassine-ui \
    $(pkg-config --cflags --libs cairo) -lm
PY=${PYTHON:-python3}
export LD_LIBRARY_PATH="$R/out" PYTHONPATH="$R/python"
sheets() {      # DIR [SCALE MM TEXT]
    d=$1; shift
    k=; [ "$GLASSINE_UI_SCHEME" = eink ] || k=$GLASSINE_UI_SCHEME
    for v in white editorial stationery scrapbook; do
        "$T/sheet" $v "$d/sheet-c-$v.png" "$d/sheet-c-$v.txt" "$@"
        GLASSINE_UI_LIB= "$PY" "$R/test/sheet.py" $v "$d/sheet-py-$v.png" "$d/sheet-py-$v.txt" "$@"
    done
    # shellcheck disable=SC2086
    "$PY" "$R/test/compare.py" "$d" $k
}
export GLASSINE_UI_SCHEME=eink
sheets "$T"
"$PY" "$R/test/compare-selftest.py" "$T"
echo "the Paper scheme:"
GLASSINE_UI_SCHEME=paper sheets "$T/paper"
cmp -s "$T/sheet-c-white.png" "$T/paper/sheet-c-white.png" && { echo "FAIL the Paper scheme draws the E-ink sheet"; exit 1; }
F=$(fc-match -f '%{file}' 'DejaVu Serif')
case $F in *DejaVuSerif*.ttf) ;; *) F= ;; esac
[ -n "$F" ] || echo "skip set in Autograph: no DejaVu Serif"
if [ -n "$F" ]; then
    echo "set in Autograph:"
    H=$T/autograph/home
    rm -rf "$H"
    mkdir -p "$H/.local/share/fonts/glassine-handwriting" "$H/.config/glassine"
    "$PY" - "$F" "$H/.local/share/fonts/glassine-handwriting/handwriting-1.ttf" <<'P'
import struct, sys
d = bytearray(open(sys.argv[1], "rb").read())
for t in range(12, 12 + 16 * struct.unpack_from(">H", d, 4)[0], 16):
    if d[t:t + 4] == b"name":
        at = struct.unpack_from(">I", d, t + 8)[0]
n, strings = struct.unpack_from(">HH", d, at + 2)
for r in range(at + 6, at + 6 + 12 * n, 12):
    plat, _, _, ident, size, off = struct.unpack_from(">6H", d, r)
    if ident in (1, 3, 4, 6, 16):       # the family and the full names; the rest keeps its place
        new = "Autograph".encode("utf-16-be" if plat in (0, 3) else "ascii")
        assert size >= len(new)
        struct.pack_into(">H", d, r + 8, len(new))
        d[at + strings + off:at + strings + off + len(new)] = new
open(sys.argv[2], "wb").write(d)
P
    (
        export HOME="$H"
        unset XDG_CONFIG_HOME XDG_DATA_HOME
        # no choice, and an unknown one: the voice's own fonts, byte for byte
        "$T/sheet" white "$T/autograph/own.png" "$T/autograph/cells.txt" 2 0 1
        echo comic-sans > "$H/.config/glassine/font"
        "$T/sheet" white "$T/autograph/unknown.png" "$T/autograph/cells.txt" 2 0 1
        cmp "$T/sheet-c-white.png" "$T/autograph/own.png" && cmp "$T/sheet-c-white.png" "$T/autograph/unknown.png"
        echo autograph > "$H/.config/glassine/font"
        sheets "$T/autograph" 2 0 1
        cmp -s "$T/sheet-c-white.png" "$T/autograph/sheet-c-white.png" && { echo "FAIL Autograph is chosen and not used"; exit 1; }
        # made anew, and gone, while a program runs; the GTK font name says the same
        "$PY" - "$H/.local/share/fonts/glassine-handwriting" <<'P'
import os, sys
from glassine_ui import paint as P
d = sys.argv[1]
assert P.autograph_installed() and P.gtk_font("IBM Plex Sans 10").startswith("Autograph ")
os.rename(d + "/handwriting-1.ttf", d + "/../../../../kept")
assert not P.autograph_installed() and P.gtk_font("IBM Plex Sans 10") == "IBM Plex Sans 10", "gone, and still used"
os.rename(d + "/../../../../kept", d + "/handwriting-2.ttf")
assert P.autograph_installed(), "a new one is not seen"
P
        rm "$H/.local/share/fonts/glassine-handwriting/handwriting-2.ttf"
        "$T/sheet" white "$T/autograph/gone.png" "$T/autograph/cells.txt" 2 0 1
        cmp "$T/sheet-c-white.png" "$T/autograph/gone.png"
    )
    echo "ok   Autograph chosen: used, and the voice's own fonts without the choice or the font"
fi
