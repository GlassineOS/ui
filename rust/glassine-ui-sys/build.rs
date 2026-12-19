// Finds libglassine-ui by its pkg-config name, as C programs do (spec 007 FR-006), and
// refuses a library of another C API major version (FR-005).
// SPDX-License-Identifier: GPL-2.0-or-later
#[path = "build/api_check.rs"]
mod api_check;

fn main() {
    println!("cargo:rerun-if-env-changed=PKG_CONFIG_PATH");
    println!("cargo:rerun-if-env-changed=PKG_CONFIG_SYSROOT_DIR");
    let lib = pkg_config::Config::new()
        .probe("glassine-ui")
        .unwrap_or_else(|e| panic!("glassine-ui is not found by pkg-config (set PKG_CONFIG_PATH): {e}"));
    let mut checked = false;
    for dir in &lib.include_paths {
        let h = dir.join("glassine-ui.h");
        if let Ok(text) = std::fs::read_to_string(&h) {
            println!("cargo:rerun-if-changed={}", h.display());
            if let Err(e) = api_check::check(&text, api_check::EXPECTED_API) {
                panic!("{}: {e}", h.display());
            }
            println!("cargo:include={}", dir.display());
            checked = true;
            break;
        }
    }
    if !checked {
        panic!("glassine-ui.h is not in the include paths pkg-config gives for glassine-ui: {:?}", lib.include_paths);
    }
}
