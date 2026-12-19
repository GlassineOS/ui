// SPDX-License-Identifier: GPL-2.0-or-later
//! Raw FFI to libglassine-ui: the C API, version 1 (`GLASSINE_UI_API`), one to one.
//!
//! Every function, type and constant of `glassine-ui.h` is here under its C name; the layouts
//! are those of the C structs (a test compiles the header and compares every size and field
//! offset). Nothing here is checked: use the `glassine-ui` crate for programs. The build
//! finds the library by its pkg-config name `glassine-ui` and fails against a library of
//! another C API version.
//!
//! The flexible layout API (`glassine-ui-flex.h`, its own contract) is not part of C API 1
//! and not mirrored here.
#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]

use std::os::raw::{c_char, c_double, c_int, c_uint};

pub use cairo_sys::cairo_t;

/// The C API version these declarations are made for.
pub const GLASSINE_UI_API: u32 = 1;

/// What the layout test compares with the C compiler's numbers: a struct's size, alignment,
/// and every field's name, offset and size.
#[derive(Debug, Clone, Copy)]
pub struct Layout {
    pub name: &'static str,
    pub size: usize,
    pub align: usize,
    /// (name, offset, size)
    pub fields: &'static [(&'static str, usize, usize)],
}

macro_rules! c_struct {
    ($(#[$m:meta])* pub struct $name:ident { $( $(#[$fm:meta])* pub $f:ident : $t:ty ),* $(,)? }) => {
        $(#[$m])*
        #[repr(C)]
        #[derive(Debug, Clone, Copy)]
        pub struct $name { $( $(#[$fm])* pub $f: $t ),* }
        impl $name {
            /// The layout of the struct as Rust has it, for the test against the C header.
            pub const LAYOUT: Layout = Layout {
                name: stringify!($name),
                size: core::mem::size_of::<$name>(),
                align: core::mem::align_of::<$name>(),
                fields: &[ $( (stringify!($f), core::mem::offset_of!($name, $f), core::mem::size_of::<$t>()) ),* ],
            };
        }
    };
}

mod voice;
pub use voice::UiVoice;

/// 0xAARRGGBB, 0 = transparent.
pub type ui_col = u32;
/// `UI_RGB(x)`: an opaque colour from 0xRRGGBB.
pub const fn UI_RGB(x: u32) -> ui_col { 0xff00_0000 | x }
/// `UI_HALF`: radius 50%.
pub const UI_HALF: f32 = -1.0;
pub const UI_NRING: usize = 8;

// the E-ink scheme's tokens shared by all voices (glassine-ui-scheme.h, generated there)
pub const UI_RULE: ui_col = UI_RGB(0xbbbbbb);
pub const UI_DIM: ui_col = UI_RGB(0xbbbbbb);
pub const UI_PAPER: ui_col = UI_RGB(0xffffff);
pub const UI_HIGHLIGHT: ui_col = UI_RGB(0xcccccc);

c_struct! {
    /// inset 2: a line round the box, drawn by hand
    pub struct UiRing { pub x: f32, pub y: f32, pub spread: f32, pub c: ui_col, pub inset: c_int }
}
c_struct! {
    pub struct UiBox {
        pub bg: ui_col,
        pub bw: f32, pub bc: ui_col, pub dashed: c_int,
        pub r: [f32; 4],
        pub ring: [UiRing; UI_NRING], pub nring: c_int,
    }
}

pub const UI_CASE_NONE: c_int = 0;
pub const UI_CASE_UPPER: c_int = 1;
pub const UI_CASE_LOWER: c_int = 2;

c_struct! {
    pub struct UiFont {
        pub family: *const c_char,
        pub weight: c_int, pub italic: c_int,
        pub px: f32,
        pub smallcaps: c_int,
        pub ls: f32,
        pub tcase: c_int,
    }
}

/// Defined by the library; only ever pointed to.
#[repr(C)]
pub struct UiMotifs { _private: [u8; 0] }

c_struct! {
    pub struct UiGc { pub cr: *mut cairo_t, pub paint: c_int, pub t: *const UiVoice }
}

pub const UI_ACCENT_SMALL: c_int = 0;
pub const UI_ACCENT_MEDIUM: c_int = 1;
pub const UI_ACCENT_LARGE: c_int = 2;
pub const UI_FASTENER: c_int = 3;
pub const UI_FASTENER_H: c_int = 44;
pub const UI_DIVIDER_H: c_int = 24;
pub const UI_UNDERLAY_CORNER: c_int = 0;
pub const UI_UNDERLAY_CENTRE: c_int = 1;
pub const UI_UNDERLAY_PATTERN: c_int = 2;

pub const UI_MM_PER_PX: f64 = 0.224;
pub const UI_FALLBACK_DENSITY: f64 = 1.0 / UI_MM_PER_PX;
pub const UI_FACTOR_SNAP: f64 = 0.03;
pub const UI_TEXT_MM_ROW: f64 = 2.8;
pub const UI_TEXT_MM_MIN: f64 = 2.0;
pub const UI_TAP_MM: f64 = 7.0;

pub const UI_DENSITY_REPORTED: c_int = 0;
pub const UI_DENSITY_MEASURED: c_int = 1;
pub const UI_DENSITY_FALLBACK: c_int = 2;

pub const UI_FONT_VOICE: c_int = 0;
pub const UI_FONT_AUTOGRAPH: c_int = 1;

c_struct! {
    pub struct UiOutputScale { pub factor: c_double, pub density: c_double, pub source: c_int, pub key: [c_char; 256] }
}

pub const UI_CONTENT_NONE: c_int = 0;
pub const UI_CONTENT_PAGE: c_int = 1;
pub const UI_CONTENT_MOTION: c_int = 2;

c_struct! {
    /// zeroed: nothing said
    pub struct UiContent { pub next: c_int }
}

/// The layouts of every struct of the API, for the test against the C header.
pub const LAYOUTS: &[Layout] = &[
    UiRing::LAYOUT, UiBox::LAYOUT, UiFont::LAYOUT, UiVoice::LAYOUT, UiGc::LAYOUT, UiOutputScale::LAYOUT, UiContent::LAYOUT,
];

extern "C" {
    /// white, editorial, stationery, scrapbook, in the E-ink scheme; `ui_nvoices` long (declared
    /// with no length: index through `as_ptr()`)
    pub static ui_voices: [*const UiVoice; 0];
    pub static ui_nvoices: c_int;
    pub fn ui_scheme() -> *const c_char;
    pub fn ui_voice_find(name: *const c_char) -> *const UiVoice;
    pub fn ui_voice_in(name: *const c_char, scheme: *const c_char) -> *const UiVoice;

    pub fn ui_draw_init();
    pub fn ui_box(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, b: *const UiBox);
    pub fn ui_box_bg(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, b: *const UiBox, bg: ui_col);
    pub fn ui_fill_rect(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, c: ui_col);
    pub fn ui_rrect(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, r: c_double, c: ui_col);
    pub fn ui_stroke_rrect(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, r: c_double, lw: c_double, c: ui_col, dashed: c_int);
    pub fn ui_hline(g: *mut UiGc, x: c_double, y: c_double, w: c_double, lw: c_double, c: ui_col, dashed: c_int);
    pub fn ui_text(g: *mut UiGc, f: *const UiFont, s: *const c_char, x: c_double, y: c_double, align: c_int, maxw: c_double, c: ui_col, h: *mut c_double) -> c_double;
    pub fn ui_text_w(g: *mut UiGc, f: *const UiFont, s: *const c_char, h: *mut c_double) -> c_double;
    pub fn ui_text_wrap(g: *mut UiGc, f: *const UiFont, s: *const c_char, x: c_double, y: c_double, w: c_double, maxlines: c_int, lh: c_double, c: ui_col) -> c_double;
    pub fn ui_icon(g: *mut UiGc, name: *const c_char, px: c_double, cx: c_double, cy: c_double, c: ui_col) -> c_int;
    pub fn ui_icon_material(g: *mut UiGc, name: *const c_char, px: c_double, cx: c_double, cy: c_double, c: ui_col) -> c_int;
    pub fn ui_icon_path(cr: *mut cairo_t, d: *const c_char, x: c_double, y: c_double, px: c_double, c: ui_col, sw: c_double);
    pub fn ui_hatch(g: *mut UiGc, x: c_double, y: c_double, w: c_double, h: c_double, r: c_double, angle: c_double, lw: c_double, step: c_double, c: ui_col);
    pub fn ui_decoration_size(v: *const UiVoice, use_: c_int, pick: c_uint, w: *mut c_double, h: *mut c_double) -> c_int;
    pub fn ui_decoration(g: *mut UiGc, use_: c_int, pick: c_uint, x: c_double, y: c_double) -> c_int;
    pub fn ui_divider(g: *mut UiGc, pick: c_uint, x: c_double, y: c_double, w: c_double) -> c_int;
    pub fn ui_underlay(g: *mut UiGc, place: c_int, pick: c_uint, x: c_double, y: c_double, w: c_double, h: c_double, r: c_double) -> c_int;
    pub fn ui_font_with(f: *const UiFont, weight: c_int) -> UiFont;
    pub fn ui_font_px(f: *const UiFont, px: f32) -> UiFont;

    pub fn ui_dev_scale(cr: *mut cairo_t) -> c_double;
    pub fn ui_snap_x(cr: *mut cairo_t, x: c_double) -> c_double;
    pub fn ui_snap_y(cr: *mut cairo_t, y: c_double) -> c_double;
    pub fn ui_snap_len(cr: *mut cairo_t, len: c_double) -> c_double;
    pub fn ui_device_px(logical: c_double, factor: c_double) -> c_int;

    /// 80, 90, 100, 120; `ui_nsize_steps` long
    pub static ui_size_steps: [c_int; 0];
    pub static ui_nsize_steps: c_int;
    pub fn ui_size_step_ok(percent: c_int) -> c_int;
    pub fn ui_text_size_ok(percent: c_int) -> c_int;
    pub fn ui_size_plausible(w_px: c_int, h_px: c_int, w_mm: c_double, h_mm: c_double) -> c_int;
    pub fn ui_density(w_px: c_int, h_px: c_int, w_mm: c_double, h_mm: c_double, kept: c_double, source: *mut c_int) -> c_double;
    pub fn ui_density_source_name(source: c_int) -> *const c_char;
    pub fn ui_factor(density: c_double, percent: c_int) -> c_double;
    pub fn ui_mm_per_px(factor: c_double, density: c_double) -> c_double;
    pub fn ui_output_key(make: *const c_char, model: *const c_char, serial: *const c_char, name: *const c_char, buf: *mut c_char, len: usize);

    pub fn ui_size_file(buf: *mut c_char, len: usize) -> c_int;
    pub fn ui_text_size_file(buf: *mut c_char, len: usize) -> c_int;
    pub fn ui_output_density_file(buf: *mut c_char, len: usize) -> c_int;
    pub fn ui_output_scale_file(buf: *mut c_char, len: usize) -> c_int;
    pub fn ui_size_read(path: *const c_char, key: *const c_char) -> c_int;
    pub fn ui_size_write(path: *const c_char, key: *const c_char, percent: c_int) -> c_int;
    pub fn ui_text_size_read(path: *const c_char) -> c_int;
    pub fn ui_text_size_write(path: *const c_char, percent: c_int) -> c_int;
    pub fn ui_font_file(buf: *mut c_char, len: usize) -> c_int;
    pub fn ui_font_read(path: *const c_char) -> c_int;
    pub fn ui_font_write(path: *const c_char, choice: c_int) -> c_int;
    pub fn ui_font_installed() -> c_int;
    pub fn ui_font_set(choice: c_int);
    pub fn ui_font_get() -> c_int;
    pub fn ui_output_density_read(path: *const c_char, key: *const c_char) -> c_double;
    pub fn ui_output_scale_read(path: *const c_char, out: *mut UiOutputScale, max: c_int) -> c_int;
    pub fn ui_output_scale_find(path: *const c_char, key: *const c_char, out: *mut UiOutputScale) -> c_int;
    pub fn ui_output_scale_write(path: *const c_char, v: *const UiOutputScale, n: c_int) -> c_int;

    pub fn ui_metrics_set(mm_per_px: c_double, text_factor: c_double, body_px: c_double, row_px: c_double);
    pub fn ui_metrics_voice(v: *const UiVoice, mm_per_px: c_double, text_factor: c_double);
    pub fn ui_metrics_get(mm_per_px: *mut c_double, text_factor: *mut c_double, body_px: *mut c_double, row_px: *mut c_double);
    pub fn ui_text_px_at(px: c_double, text_factor: c_double, body_px: c_double, row_px: c_double, mm_per_px: c_double) -> c_double;
    pub fn ui_grown_px(px: c_double) -> c_double;
    pub fn ui_text_px(f: *const UiFont) -> f32;
    pub fn ui_grow(h: c_double, f: *const UiFont, lines: c_double, lh: c_double) -> c_double;
    pub fn ui_min_tap() -> c_double;

    pub fn ui_content_page(c: *mut UiContent);
    pub fn ui_content_step(c: *mut UiContent);
    pub fn ui_content_end(c: *mut UiContent);
    pub fn ui_content_frame(c: *mut UiContent, sent: c_int) -> c_int;
}
