// Shared by the tests: the installed header and the C compiler, found the way the build does.
// SPDX-License-Identifier: GPL-2.0-or-later
#![allow(dead_code)]
use std::path::PathBuf;
use std::process::Command;

pub fn pkg_config(args: &[&str]) -> String {
    let out = Command::new("pkg-config").args(args).arg("glassine-ui").output().expect("pkg-config runs");
    assert!(out.status.success(), "pkg-config glassine-ui failed (PKG_CONFIG_PATH?): {}", String::from_utf8_lossy(&out.stderr));
    String::from_utf8(out.stdout).unwrap()
}

/// The `-I` directories of `pkg-config --cflags glassine-ui` (cairo's included).
pub fn include_flags() -> Vec<String> {
    pkg_config(&["--cflags"]).split_whitespace().map(String::from).collect()
}

pub fn header_path() -> PathBuf {
    for f in include_flags() {
        if let Some(dir) = f.strip_prefix("-I") {
            let p = PathBuf::from(dir).join("glassine-ui.h");
            if p.exists() {
                return p;
            }
        }
    }
    panic!("glassine-ui.h is not on pkg-config's include path");
}

pub fn header() -> String {
    std::fs::read_to_string(header_path()).unwrap()
}

/// Compile `src` (C text) with the C compiler against the header, run it, give its output.
pub fn run_c(name: &str, src: &str) -> String {
    let dir = PathBuf::from(env!("CARGO_TARGET_TMPDIR")).join("c-checks");
    std::fs::create_dir_all(&dir).unwrap();
    let c = dir.join(format!("{name}.c"));
    let exe = dir.join(name);
    std::fs::write(&c, src).unwrap();
    let cc = std::env::var("CC").unwrap_or_else(|_| "cc".into());
    let st = Command::new(cc)
        .args(["-O1", "-Wall", "-o"]).arg(&exe).arg(&c).args(include_flags()).arg("-lm")
        .status().expect("cc runs");
    assert!(st.success(), "the C check {name} does not compile");
    let out = Command::new(&exe).output().expect("the C check runs");
    assert!(out.status.success(), "the C check {name} failed");
    String::from_utf8(out.stdout).unwrap()
}
