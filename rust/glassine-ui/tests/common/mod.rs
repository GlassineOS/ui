// Shared by the tests: the C reference program (reference.c) built and run against the
// installed library, and the comparison of its numbers with the binding's.
// SPDX-License-Identifier: GPL-2.0-or-later
#![allow(dead_code)]
use std::path::PathBuf;
use std::process::Command;
use std::sync::{Mutex, MutexGuard, OnceLock};

/// The library keeps process-wide state (metrics, the font choice): tests that touch it or
/// draw text take turns.
static LOCK: Mutex<()> = Mutex::new(());
pub fn lock() -> MutexGuard<'static, ()> { LOCK.lock().unwrap_or_else(|e| e.into_inner()) }

pub fn tmp(name: &str) -> PathBuf {
    let d = PathBuf::from(env!("CARGO_TARGET_TMPDIR")).join(name);
    let _ = std::fs::remove_dir_all(&d);
    std::fs::create_dir_all(&d).unwrap();
    d
}

fn pkg_config(args: &[&str]) -> Vec<String> {
    let out = Command::new("pkg-config").args(args).arg("glassine-ui").output().expect("pkg-config runs");
    assert!(out.status.success(), "pkg-config glassine-ui failed (PKG_CONFIG_PATH?)");
    String::from_utf8(out.stdout).unwrap().split_whitespace().map(String::from).collect()
}

fn reference_exe() -> &'static PathBuf {
    static EXE: OnceLock<PathBuf> = OnceLock::new();
    EXE.get_or_init(|| {
        let dir = tmp("c-reference");
        let exe = dir.join("reference");
        let src = PathBuf::from(env!("CARGO_MANIFEST_DIR")).join("tests/reference.c");
        let cc = std::env::var("CC").unwrap_or_else(|_| "cc".into());
        let st = Command::new(cc)
            .args(["-O2", "-ffp-contract=off", "-Wall", "-o"]).arg(&exe).arg(&src)
            .args(pkg_config(&["--cflags", "--libs"])).arg("-lm")
            .status().expect("cc runs");
        assert!(st.success(), "tests/reference.c does not compile against the installed header");
        exe
    })
}

/// Runs the C reference program; its output.
pub fn reference(args: &[&str]) -> String {
    let out = Command::new(reference_exe()).args(args).output().expect("the C reference runs");
    assert!(out.status.success(), "the C reference failed: {}", String::from_utf8_lossy(&out.stderr));
    String::from_utf8(out.stdout).unwrap()
}

/// A line of output as tokens; two lines are equal when their numbers are the same numbers
/// and their words the same words.
pub fn same_line(a: &str, b: &str) -> bool {
    let (ta, tb): (Vec<_>, Vec<_>) = (a.split_whitespace().collect(), b.split_whitespace().collect());
    ta.len() == tb.len()
        && ta.iter().zip(&tb).all(|(x, y)| match (x.parse::<f64>(), y.parse::<f64>()) {
            (Ok(p), Ok(q)) => p == q || (p.is_nan() && q.is_nan()),
            _ => x == y,
        })
}

pub fn assert_lines(what: &str, rust: &[String], c: &[&str]) {
    for (i, (r, c)) in rust.iter().zip(c).enumerate() {
        assert!(same_line(r, c), "{what}, line {i}:\n  rust {r}\n  c    {c}");
    }
    assert_eq!(rust.len(), c.len(), "{what}: the number of lines");
}

/// The sections ("== tag") of the C program's output.
pub fn sections(out: &str) -> std::collections::BTreeMap<String, Vec<&str>> {
    let mut m = std::collections::BTreeMap::new();
    let mut cur = String::new();
    for l in out.lines() {
        if let Some(t) = l.strip_prefix("== ") {
            cur = t.to_string();
            m.insert(cur.clone(), Vec::new());
        } else if !cur.is_empty() {
            m.get_mut(&cur).unwrap().push(l);
        }
    }
    m
}

/// A number as the C program prints it (shortest form that parses back to the same number).
pub fn n(v: f64) -> String { format!("{v:?}") }
