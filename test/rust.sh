#!/bin/sh
# The Rust binding (spec 007): install the library into a stage prefix, as test/c-api.sh does,
# and build and test the two crates against it with pkg-config glassine-ui.
set -eu
R=$(cd "$(dirname "$0")/.." && pwd)
T=$R/out/test-rust
STAGE=$T/stage
mkdir -p "$T"
command -v cargo >/dev/null || { echo "cargo not found: make check-rust needs a Rust toolchain" >&2; exit 1; }
# its own object dir: the stage's pc file names the stage, not PREFIX
make -s -C "$R" install O=out/test-rust/build PREFIX="$STAGE" >/dev/null
export PKG_CONFIG_PATH="$STAGE/lib/pkgconfig"
export LD_LIBRARY_PATH="$STAGE/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
# nothing of the person's choices (font, sizes) reaches the tests
export XDG_CONFIG_HOME="$T/config" XDG_RUNTIME_DIR="$T/run"
mkdir -p "$XDG_CONFIG_HOME" "$XDG_RUNTIME_DIR"
export CARGO_TARGET_DIR="${CARGO_TARGET_DIR:-$R/rust/target}"
# the generated voice code is current
python3 "$R/rust/tools/gen-voice-fields" --check
cd "$R/rust"
cargo test --locked --workspace
sh "$R/rust/tests/api-mismatch.sh" "$T"
# the example: a card of every voice in both schemes
rm -rf "$T/cards"
cargo run --locked -q --example cards -- "$T/cards" >/dev/null
test "$(ls "$T/cards"/card-*.png | wc -l)" -eq 8
echo "ok   the example drew 8 cards to $T/cards"
