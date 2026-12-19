// SPDX-License-Identifier: GPL-2.0-or-later
//! Strings and paths across the C boundary.
use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int};
use std::path::Path;

/// A C string from Rust text. An interior NUL ends the string, as it would for a C caller.
pub(crate) fn cstr(s: &str) -> CString {
    let end = s.bytes().position(|b| b == 0).unwrap_or(s.len());
    CString::new(&s.as_bytes()[..end]).expect("no NUL left")
}

pub(crate) fn path_cstr(p: &Path) -> CString {
    use std::os::unix::ffi::OsStrExt;
    let b = p.as_os_str().as_bytes();
    let end = b.iter().position(|&c| c == 0).unwrap_or(b.len());
    CString::new(&b[..end]).expect("no NUL left")
}

/// An optional path as the C calls take it: `None` is NULL, the file's own place.
pub(crate) struct OptPath(Option<CString>);
impl OptPath {
    pub(crate) fn new(p: Option<&Path>) -> Self { OptPath(p.map(path_cstr)) }
    pub(crate) fn ptr(&self) -> *const c_char { self.0.as_ref().map_or(std::ptr::null(), |c| c.as_ptr()) }
}

/// Text of the library's static data. NULL, and text that is not UTF-8, read as "".
pub(crate) fn static_str(p: *const c_char) -> &'static str {
    if p.is_null() {
        return "";
    }
    // SAFETY: the library's strings are NUL-terminated and live as long as the process
    unsafe { CStr::from_ptr(p) }.to_str().unwrap_or("")
}

/// A call that fills a buffer and says by its result whether it fit (`ui_size_file` and the like).
pub(crate) fn fill(f: impl FnOnce(*mut c_char, usize) -> c_int) -> Option<String> {
    let mut buf = vec![0 as c_char; 4096];
    if f(buf.as_mut_ptr(), buf.len()) == 0 {
        return None;
    }
    // SAFETY: the call wrote a NUL-terminated string into buf
    let s = unsafe { CStr::from_ptr(buf.as_ptr()) };
    Some(s.to_string_lossy().into_owned())
}
