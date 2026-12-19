// The check that the library is the C API this crate was written for (spec 007 FR-005).
// Included by build.rs and by tests/api_check.rs, so that the test runs the very code.
// SPDX-License-Identifier: GPL-2.0-or-later

/// The C API version this crate mirrors (`GLASSINE_UI_API` in glassine-ui.h).
#[allow(dead_code)]
pub const EXPECTED_API: u32 = 1;

/// The value of `#define GLASSINE_UI_API N` in a header's text.
#[allow(dead_code)]
pub fn api_of_header(text: &str) -> Option<u32> {
    for line in text.lines() {
        let mut words = line.split_whitespace();
        // `#define` or `# define`
        let Some(first) = words.next() else { continue };
        let define = if first == "#" { words.next() == Some("define") } else { first == "#define" };
        if define && words.next() == Some("GLASSINE_UI_API") {
            return words.next().and_then(|v| v.parse().ok());
        }
    }
    None
}

/// Ok when the header declares the expected API version, else what is wrong, as a sentence.
#[allow(dead_code)]
pub fn check(text: &str, expected: u32) -> Result<(), String> {
    match api_of_header(text) {
        Some(v) if v == expected => Ok(()),
        Some(v) => Err(format!(
            "libglassine-ui declares C API {v}, this crate is made for C API {expected}: use the crate version that follows the library's major version"
        )),
        None => Err("glassine-ui.h has no GLASSINE_UI_API: this is not a glassine-ui library this crate knows".to_string()),
    }
}
