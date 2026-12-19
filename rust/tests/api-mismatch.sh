#!/bin/sh
# FR-005 end to end: the sys crate does not build against a library that declares another C API.
set -eu
T=${1:?scratch dir}
F=$T/mismatch
rm -rf "$F"
mkdir -p "$F/include/glassine-ui" "$F/lib/pkgconfig"
sed 's/^#define GLASSINE_UI_API 1/#define GLASSINE_UI_API 2/' "$(pkg-config --variable=includedir glassine-ui)/glassine-ui/glassine-ui.h" \
    > "$F/include/glassine-ui/glassine-ui.h"
grep -q '^#define GLASSINE_UI_API 2' "$F/include/glassine-ui/glassine-ui.h"
sed -e "s|^includedir=.*|includedir=$F/include|" "$(pkg-config --variable=pcfiledir glassine-ui)/glassine-ui.pc" > "$F/lib/pkgconfig/glassine-ui.pc"
if PKG_CONFIG_PATH="$F/lib/pkgconfig" CARGO_TARGET_DIR="$F/target" cargo build --locked -p glassine-ui-sys >"$F/log" 2>&1; then
    echo "FAIL the build against C API 2 succeeded"; exit 1
fi
grep -q "declares C API 2" "$F/log" || { echo "FAIL the build failed for another reason:"; cat "$F/log"; exit 1; }
echo "ok   the build fails against a library of C API 2"
