#!/bin/sh
# The fluid layout and arranging (src/glassine-ui-flex.h) from a separate program: install into a
# stage prefix, build test/flex.c with pkg-config glassine-ui from there, run it.
set -eu
R=$(cd "$(dirname "$0")/.." && pwd)
T=$R/out/test
STAGE=$T/stage-flex
mkdir -p "$T"
make -s -C "$R" install O=out/test/build-flex PREFIX="$STAGE" >/dev/null
export PKG_CONFIG_PATH="$STAGE/lib/pkgconfig"
${CC:-cc} -O2 -Wall -o "$T/flex" "$R/test/flex.c" $(pkg-config --cflags --libs glassine-ui) -lm
G_DEBUG=fatal-criticals LD_LIBRARY_PATH="$STAGE/lib" "$T/flex"
