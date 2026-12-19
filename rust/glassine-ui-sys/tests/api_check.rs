// FR-005: the check that refuses a library of another C API major version.
// SPDX-License-Identifier: GPL-2.0-or-later
#[path = "../build/api_check.rs"]
mod api_check;
mod common;

#[test]
fn the_installed_header_is_the_expected_api() {
    assert_eq!(api_check::api_of_header(&common::header()), Some(api_check::EXPECTED_API));
    assert!(api_check::check(&common::header(), api_check::EXPECTED_API).is_ok());
    assert_eq!(glassine_ui_sys::GLASSINE_UI_API, api_check::EXPECTED_API);
}

#[test]
fn another_major_version_fails() {
    let h2 = "#ifndef X\n#define GLASSINE_UI_API 2\n#endif\n";
    let e = api_check::check(h2, 1).unwrap_err();
    assert!(e.contains("C API 2") && e.contains("C API 1"), "{e}");
    assert!(api_check::check("#define GLASSINE_UI_API 0\n", 1).is_err());
    assert!(api_check::check("#define GLASSINE_UI_API_X 1\n", 1).is_err(), "a longer name is no match");
    assert!(api_check::check("/* nothing */\n", 1).is_err());
    assert!(api_check::check("# define GLASSINE_UI_API 1 /* v1 */\n", 1).is_ok());
}
