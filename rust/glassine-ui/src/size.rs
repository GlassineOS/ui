// SPDX-License-Identifier: GPL-2.0-or-later
//! The size of the interface, the person's choices and the text metrics (README "Interface size").
use crate::util::{cstr, fill, static_str, OptPath};
use crate::voice::Voice;
use crate::types::Font;
use glassine_ui_sys as sys;
use std::os::raw::{c_char, c_int};
use std::path::Path;

/// A file call that did not succeed (the C calls' -1).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Error;
impl std::fmt::Display for Error {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result { f.write_str("glassine-ui file call failed") }
}
impl std::error::Error for Error {}

fn done(r: c_int) -> Result<(), Error> { if r == 0 { Ok(()) } else { Err(Error) } }

/// The millimetres of a design pixel at the interface size Default (`UI_MM_PER_PX`).
pub const MM_PER_PX: f64 = sys::UI_MM_PER_PX;
/// The density of an output of unknown size (`UI_FALLBACK_DENSITY`).
pub const FALLBACK_DENSITY: f64 = sys::UI_FALLBACK_DENSITY;
pub const FACTOR_SNAP: f64 = sys::UI_FACTOR_SNAP;
pub const TEXT_MM_ROW: f64 = sys::UI_TEXT_MM_ROW;
pub const TEXT_MM_MIN: f64 = sys::UI_TEXT_MM_MIN;
pub const TAP_MM: f64 = sys::UI_TAP_MM;

/// Where a density came from (`UI_DENSITY_*`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DensitySource { Reported = 0, Measured = 1, Fallback = 2 }

impl DensitySource {
    fn from_raw(r: c_int) -> DensitySource {
        match r { sys::UI_DENSITY_REPORTED => DensitySource::Reported, sys::UI_DENSITY_MEASURED => DensitySource::Measured, _ => DensitySource::Fallback }
    }
    /// `ui_density_source_name`: `reported`, `measured` or `fallback`.
    pub fn name(self) -> &'static str {
        // SAFETY: a plain number
        static_str(unsafe { sys::ui_density_source_name(self as c_int) })
    }
}

/// `ui_size_steps`: 80, 90, 100, 120.
pub fn size_steps() -> Vec<i32> {
    // SAFETY: ui_size_steps has ui_nsize_steps entries
    unsafe { (0..sys::ui_nsize_steps as usize).map(|i| *sys::ui_size_steps.as_ptr().add(i)).collect() }
}
/// `ui_size_step_ok`: one of the steps.
pub fn size_step_ok(percent: i32) -> bool {
    // SAFETY: plain numbers
    unsafe { sys::ui_size_step_ok(percent) != 0 }
}
/// `ui_text_size_ok`: 100..150, a multiple of 5.
pub fn text_size_ok(percent: i32) -> bool {
    // SAFETY: as above
    unsafe { sys::ui_text_size_ok(percent) != 0 }
}
/// `ui_size_plausible`: does a reported physical size count?
pub fn size_plausible(w_px: i32, h_px: i32, w_mm: f64, h_mm: f64) -> bool {
    // SAFETY: as above
    unsafe { sys::ui_size_plausible(w_px, h_px, w_mm, h_mm) != 0 }
}
/// `ui_density`: an output's density and where it came from. `kept` is the kept one (1..100;
/// 0: none).
pub fn density(w_px: i32, h_px: i32, w_mm: f64, h_mm: f64, kept: f64) -> (f64, DensitySource) {
    let mut src = 0;
    // SAFETY: src is an int
    let d = unsafe { sys::ui_density(w_px, h_px, w_mm, h_mm, kept, &mut src) };
    (d, DensitySource::from_raw(src))
}
/// `ui_factor`: device pixels per design pixel for a density and an interface size in percent.
pub fn factor(density: f64, percent: i32) -> f64 {
    // SAFETY: plain numbers
    unsafe { sys::ui_factor(density, percent) }
}
/// `ui_mm_per_px`: the millimetres of a design pixel on the glass at a factor.
pub fn mm_per_px(factor: f64, density: f64) -> f64 {
    // SAFETY: as above
    unsafe { sys::ui_mm_per_px(factor, density) }
}
/// `ui_output_key`: "MAKE MODEL SERIAL" (a missing part is "Unknown"), or the connector name
/// when all three are unknown. Each part may be `None` (NULL).
pub fn output_key(make: Option<&str>, model: Option<&str>, serial: Option<&str>, name: Option<&str>) -> String {
    let c: Vec<_> = [make, model, serial, name].iter().map(|s| s.map(cstr)).collect();
    let p = |i: usize| c[i].as_ref().map_or(std::ptr::null(), |s| s.as_ptr());
    let mut buf = vec![0 as c_char; 4096];
    // SAFETY: buf is len bytes; the strings are C strings or NULL
    unsafe { sys::ui_output_key(p(0), p(1), p(2), p(3), buf.as_mut_ptr(), buf.len()) };
    // SAFETY: the call wrote a NUL-terminated string
    unsafe { std::ffi::CStr::from_ptr(buf.as_ptr()) }.to_string_lossy().into_owned()
}

/// `$XDG_CONFIG_HOME/glassine/ui-size`; `None` when there is none.
pub fn size_file() -> Option<String> { fill(|b, n| unsafe { sys::ui_size_file(b, n) }) }
/// `$XDG_CONFIG_HOME/glassine/text-size`.
pub fn text_size_file() -> Option<String> { fill(|b, n| unsafe { sys::ui_text_size_file(b, n) }) }
/// `$XDG_CONFIG_HOME/glassine/output-density`.
pub fn output_density_file() -> Option<String> { fill(|b, n| unsafe { sys::ui_output_density_file(b, n) }) }
/// `$XDG_RUNTIME_DIR/glassine/output-scale`; `None` without XDG_RUNTIME_DIR.
pub fn output_scale_file() -> Option<String> { fill(|b, n| unsafe { sys::ui_output_scale_file(b, n) }) }

/// `ui_size_read`: the output's step; 100 without a line. `path` `None`: the file's own place.
pub fn size_read(path: Option<&Path>, key: &str) -> i32 {
    let (p, k) = (OptPath::new(path), cstr(key));
    // SAFETY: C strings or NULL
    unsafe { sys::ui_size_read(p.ptr(), k.as_ptr()) }
}
/// `ui_size_write`: keeps the other lines; 100 removes the line.
pub fn size_write(path: Option<&Path>, key: &str, percent: i32) -> Result<(), Error> {
    let (p, k) = (OptPath::new(path), cstr(key));
    // SAFETY: as above
    done(unsafe { sys::ui_size_write(p.ptr(), k.as_ptr(), percent) })
}
/// `ui_text_size_read`: 100 without a file or with other content.
pub fn text_size_read(path: Option<&Path>) -> i32 {
    let p = OptPath::new(path);
    // SAFETY: as above
    unsafe { sys::ui_text_size_read(p.ptr()) }
}
pub fn text_size_write(path: Option<&Path>, percent: i32) -> Result<(), Error> {
    let p = OptPath::new(path);
    // SAFETY: as above
    done(unsafe { sys::ui_text_size_write(p.ptr(), percent) })
}
/// `ui_output_density_read`: the kept density of an output; `None` when none is kept.
pub fn output_density_read(path: Option<&Path>, key: &str) -> Option<f64> {
    let (p, k) = (OptPath::new(path), cstr(key));
    // SAFETY: as above
    let d = unsafe { sys::ui_output_density_read(p.ptr(), k.as_ptr()) };
    (d != 0.0).then_some(d)
}

/// One output's line of the output-scale file.
#[derive(Clone, Debug, PartialEq)]
pub struct OutputScale {
    pub factor: f64,
    pub density: f64,
    pub source: DensitySource,
    pub key: String,
}

impl OutputScale {
    fn from_raw(r: &sys::UiOutputScale) -> OutputScale {
        // SAFETY: key is NUL-terminated by the library
        let key = unsafe { std::ffi::CStr::from_ptr(r.key.as_ptr()) }.to_string_lossy().into_owned();
        OutputScale { factor: r.factor, density: r.density, source: DensitySource::from_raw(r.source), key }
    }
    fn to_raw(&self) -> sys::UiOutputScale {
        let mut key = [0 as c_char; 256];
        for (d, s) in key.iter_mut().zip(self.key.bytes().take(255).take_while(|&b| b != 0)) {
            *d = s as c_char;
        }
        sys::UiOutputScale { factor: self.factor, density: self.density, source: self.source as c_int, key }
    }
}

/// `ui_output_scale_read`: every output of the file.
pub fn output_scale_read(path: Option<&Path>) -> Vec<OutputScale> {
    let p = OptPath::new(path);
    // SAFETY: with max 0 nothing is stored; it returns how many the file has
    let n = unsafe { sys::ui_output_scale_read(p.ptr(), std::ptr::null_mut(), 0) };
    if n <= 0 {
        return Vec::new();
    }
    // SAFETY: an all-zero UiOutputScale is valid plain data
    let mut v: Vec<sys::UiOutputScale> = vec![unsafe { std::mem::zeroed() }; n as usize];
    // SAFETY: v has n entries
    let got = unsafe { sys::ui_output_scale_read(p.ptr(), v.as_mut_ptr(), n) };
    v.iter().take(got.min(n) as usize).map(OutputScale::from_raw).collect()
}
/// `ui_output_scale_find`: the line of one output.
pub fn output_scale_find(path: Option<&Path>, key: &str) -> Option<OutputScale> {
    let (p, k) = (OptPath::new(path), cstr(key));
    // SAFETY: an all-zero UiOutputScale is valid plain data
    let mut o: sys::UiOutputScale = unsafe { std::mem::zeroed() };
    // SAFETY: o is a UiOutputScale
    let found = unsafe { sys::ui_output_scale_find(p.ptr(), k.as_ptr(), &mut o) };
    (found != 0).then(|| OutputScale::from_raw(&o))
}
/// `ui_output_scale_write`: the whole file.
pub fn output_scale_write(path: Option<&Path>, outputs: &[OutputScale]) -> Result<(), Error> {
    let p = OptPath::new(path);
    let v: Vec<_> = outputs.iter().map(OutputScale::to_raw).collect();
    // SAFETY: v has outputs.len() entries
    done(unsafe { sys::ui_output_scale_write(p.ptr(), v.as_ptr(), v.len() as c_int) })
}

/// The person's choice of font (`UI_FONT_*`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum FontChoice { Voice = 0, Autograph = 1 }

impl FontChoice {
    fn from_raw(r: c_int) -> FontChoice { if r == sys::UI_FONT_AUTOGRAPH { FontChoice::Autograph } else { FontChoice::Voice } }
}
/// `ui_font_file`: `$XDG_CONFIG_HOME/glassine/font`.
pub fn font_file() -> Option<String> { fill(|b, n| unsafe { sys::ui_font_file(b, n) }) }
/// `ui_font_read`; `path` `None`: the file above.
pub fn font_read(path: Option<&Path>) -> FontChoice {
    let p = OptPath::new(path);
    // SAFETY: as above
    FontChoice::from_raw(unsafe { sys::ui_font_read(p.ptr()) })
}
pub fn font_write(path: Option<&Path>, choice: FontChoice) -> Result<(), Error> {
    let p = OptPath::new(path);
    // SAFETY: as above
    done(unsafe { sys::ui_font_write(p.ptr(), choice as c_int) })
}
/// `ui_font_installed`: there is an Autograph to use.
pub fn font_installed() -> bool {
    // SAFETY: no arguments
    unsafe { sys::ui_font_installed() != 0 }
}
/// `ui_font_set`: the choice for this process, without the file.
pub fn font_set(choice: FontChoice) {
    // SAFETY: a plain number
    unsafe { sys::ui_font_set(choice as c_int) }
}
pub fn font_get() -> FontChoice {
    // SAFETY: no arguments
    FontChoice::from_raw(unsafe { sys::ui_font_get() })
}

/// The text size and the minimums: one state for the process, read by every text call.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Metrics {
    /// The millimetres of a design pixel on the glass; 0: unknown, no minimums.
    pub mm_per_px: f64,
    /// 1.0 to 1.5.
    pub text_factor: f64,
    pub body_px: f64,
    pub row_px: f64,
}

/// `ui_metrics_set`.
pub fn metrics_set(m: Metrics) {
    // SAFETY: plain numbers
    unsafe { sys::ui_metrics_set(m.mm_per_px, m.text_factor, m.body_px, m.row_px) }
}
/// `ui_metrics_voice`: the voice's body and row sizes; reads the font file again.
pub fn metrics_voice(v: Voice, mm_per_px: f64, text_factor: f64) {
    // SAFETY: the voice is valid
    unsafe { sys::ui_metrics_voice(v.raw(), mm_per_px, text_factor) }
}
/// `ui_metrics_get`.
pub fn metrics() -> Metrics {
    let (mut a, mut b, mut c, mut d) = (0.0, 0.0, 0.0, 0.0);
    // SAFETY: four doubles
    unsafe { sys::ui_metrics_get(&mut a, &mut b, &mut c, &mut d) };
    Metrics { mm_per_px: a, text_factor: b, body_px: c, row_px: d }
}
/// `ui_text_px_at`: the size a type style of `px` design pixels is drawn at.
pub fn text_px_at(px: f64, text_factor: f64, body_px: f64, row_px: f64, mm_per_px: f64) -> f64 {
    // SAFETY: plain numbers
    unsafe { sys::ui_text_px_at(px, text_factor, body_px, row_px, mm_per_px) }
}
/// `ui_grown_px`: with the process's metrics.
pub fn grown_px(px: f64) -> f64 {
    // SAFETY: as above
    unsafe { sys::ui_grown_px(px) }
}
/// `ui_grow`: the height of a box that holds `lines` lines of text in `f` once the text has grown.
pub fn grow(h: f64, f: &Font, lines: f64, line_height: f64) -> f64 {
    // SAFETY: the font is valid
    unsafe { sys::ui_grow(h, f.raw(), lines, line_height) }
}
/// `ui_min_tap`: the least width and height of a control that takes a tap; 0 while mm_per_px is unknown.
pub fn min_tap() -> f64 {
    // SAFETY: no arguments
    unsafe { sys::ui_min_tap() }
}
