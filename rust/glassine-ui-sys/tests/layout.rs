// FR-001/FR-002: the structs have the C layout, the constants the C values, and every function
// of the header is declared. The numbers come from the C compiler on the installed header.
// SPDX-License-Identifier: GPL-2.0-or-later
use glassine_ui_sys as sys;
use std::collections::BTreeSet;
mod common;

#[test]
fn struct_layouts_equal_the_c_ones() {
    let mut src = String::from("#include <stdio.h>\n#include <stddef.h>\n#include <glassine-ui.h>\nint main(void){\n");
    for l in sys::LAYOUTS {
        src += &format!("printf(\"struct {n} %zu %zu\\n\", sizeof({n}), _Alignof({n}));\n", n = l.name);
        for (f, _, _) in l.fields {
            src += &format!(
                "printf(\"field {n} {f} %zu %zu\\n\", offsetof({n}, {f}), sizeof((({n}*)0)->{f}));\n",
                n = l.name
            );
        }
    }
    src += "return 0;}\n";
    let c = common::run_c("layout", &src);
    let mut want = c.lines();
    for l in sys::LAYOUTS {
        assert_eq!(want.next().unwrap(), format!("struct {} {} {}", l.name, l.size, l.align), "{}", l.name);
        for (f, off, size) in l.fields {
            assert_eq!(want.next().unwrap(), format!("field {} {f} {off} {size}", l.name), "{}.{f}", l.name);
        }
    }
    assert!(want.next().is_none());
}

#[test]
fn constants_equal_the_c_ones() {
    let rust: &[(&str, f64)] = &[
        ("UI_NRING", sys::UI_NRING as f64), ("UI_HALF", sys::UI_HALF as f64),
        ("UI_RULE", sys::UI_RULE as f64), ("UI_DIM", sys::UI_DIM as f64), ("UI_PAPER", sys::UI_PAPER as f64),
        ("UI_HIGHLIGHT", sys::UI_HIGHLIGHT as f64),
        ("UI_CASE_NONE", sys::UI_CASE_NONE as f64), ("UI_CASE_UPPER", sys::UI_CASE_UPPER as f64), ("UI_CASE_LOWER", sys::UI_CASE_LOWER as f64),
        ("UI_ACCENT_SMALL", sys::UI_ACCENT_SMALL as f64), ("UI_ACCENT_MEDIUM", sys::UI_ACCENT_MEDIUM as f64),
        ("UI_ACCENT_LARGE", sys::UI_ACCENT_LARGE as f64), ("UI_FASTENER", sys::UI_FASTENER as f64),
        ("UI_FASTENER_H", sys::UI_FASTENER_H as f64), ("UI_DIVIDER_H", sys::UI_DIVIDER_H as f64),
        ("UI_UNDERLAY_CORNER", sys::UI_UNDERLAY_CORNER as f64), ("UI_UNDERLAY_CENTRE", sys::UI_UNDERLAY_CENTRE as f64),
        ("UI_UNDERLAY_PATTERN", sys::UI_UNDERLAY_PATTERN as f64),
        ("UI_MM_PER_PX", sys::UI_MM_PER_PX), ("UI_FALLBACK_DENSITY", sys::UI_FALLBACK_DENSITY),
        ("UI_FACTOR_SNAP", sys::UI_FACTOR_SNAP), ("UI_TEXT_MM_ROW", sys::UI_TEXT_MM_ROW),
        ("UI_TEXT_MM_MIN", sys::UI_TEXT_MM_MIN), ("UI_TAP_MM", sys::UI_TAP_MM),
        ("UI_DENSITY_REPORTED", sys::UI_DENSITY_REPORTED as f64), ("UI_DENSITY_MEASURED", sys::UI_DENSITY_MEASURED as f64),
        ("UI_DENSITY_FALLBACK", sys::UI_DENSITY_FALLBACK as f64),
        ("UI_FONT_VOICE", sys::UI_FONT_VOICE as f64), ("UI_FONT_AUTOGRAPH", sys::UI_FONT_AUTOGRAPH as f64),
        ("UI_CONTENT_NONE", sys::UI_CONTENT_NONE as f64), ("UI_CONTENT_PAGE", sys::UI_CONTENT_PAGE as f64),
        ("UI_CONTENT_MOTION", sys::UI_CONTENT_MOTION as f64),
        ("GLASSINE_UI_API", sys::GLASSINE_UI_API as f64),
    ];
    let mut src = String::from("#include <stdio.h>\n#include <glassine-ui.h>\nint main(void){\n");
    for (n, _) in rust {
        src += &format!("printf(\"{n} %.17g\\n\", (double)({n}));\n");
    }
    src += "return 0;}\n";
    let c = common::run_c("constants", &src);
    for ((n, v), line) in rust.iter().zip(c.lines()) {
        let (cn, cv) = line.split_once(' ').unwrap();
        assert_eq!(cn, *n);
        assert_eq!(cv.parse::<f64>().unwrap(), *v, "{n}");
    }
    assert_eq!(sys::UI_RGB(0x123456), 0xff123456);
}

#[test]
fn every_function_of_the_header_is_declared() {
    let h = common::header();
    // drop comments and preprocessor lines
    let mut text = String::new();
    let mut rest = h.as_str();
    while let Some(i) = rest.find("/*") {
        text += &rest[..i];
        rest = &rest[i + 2 + rest[i + 2..].find("*/").unwrap() + 2..];
    }
    text += rest;
    let mut c_fns = BTreeSet::new();
    for stmt in text.split(';') {
        let stmt = stmt.trim();
        // keep what follows the last preprocessor line (`#define ... \n`)
        let stmt: String = stmt.lines().filter(|l| !l.trim_start().starts_with('#')).collect::<Vec<_>>().join(" ");
        if stmt.contains("typedef") || stmt.contains("extern ") || stmt.starts_with("enum") { continue; }
        if let Some(p) = stmt.find('(') {
            let name = stmt[..p].trim().rsplit(|c: char| !(c.is_alphanumeric() || c == '_')).next().unwrap();
            if name.starts_with("ui_") { c_fns.insert(name.to_string()); }
        }
    }
    let src = include_str!("../src/lib.rs");
    let rust: BTreeSet<String> = src.lines()
        .filter_map(|l| l.trim().strip_prefix("pub fn ").or_else(|| l.trim().strip_prefix("pub static ")))
        .filter_map(|l| l.split(|c| c == '(' || c == ':').next().map(|s| s.to_string()))
        .filter(|n| n.starts_with("ui_")).collect();
    let missing: Vec<_> = c_fns.difference(&rust).collect();
    assert!(missing.is_empty(), "declared in glassine-ui.h, missing in glassine-ui-sys: {missing:?}");
    assert!(c_fns.len() > 60, "the header parse found only {} functions", c_fns.len());
    // and the data the header declares extern
    for v in ["ui_voices", "ui_nvoices", "ui_size_steps", "ui_nsize_steps"] {
        assert!(rust.contains(v), "{v}");
    }
}

#[test]
fn the_voice_struct_has_the_headers_fields_in_order() {
    // the names of UiVoice's fields as the header declares them
    let h = common::header();
    let start = h.find("typedef struct {\n    const char *name;").expect("UiVoice");
    let body = &h[start..start + h[start..].find("} UiVoice;").unwrap()];
    let mut clean = String::new();
    let mut rest = body;
    while let Some(i) = rest.find("/*") {
        clean += &rest[..i];
        rest = &rest[i + 2 + rest[i + 2..].find("*/").unwrap() + 2..];
    }
    clean += rest;
    let mut names = Vec::new();
    for decl in clean.trim_start_matches("typedef struct {").split(';') {
        let decl = decl.trim();
        if decl.is_empty() { continue; }
        let mut parts = decl.split(',');
        let first = parts.next().unwrap().trim();
        let first = first.split('[').next().unwrap();
        names.push(first.rsplit(|c: char| !(c.is_alphanumeric() || c == '_')).next().unwrap().to_string());
        for p in parts {
            names.push(p.trim().trim_start_matches('*').split('[').next().unwrap().trim().to_string());
        }
    }
    let rust: Vec<String> = sys::UiVoice::LAYOUT.fields.iter().map(|f| f.0.to_string()).collect();
    assert_eq!(names, rust, "UiVoice changed: run rust/tools/gen-voice-fields");
}
