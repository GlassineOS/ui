// SPDX-License-Identifier: GPL-2.0-or-later
//! The drawing calls, in two kinds of context: [`Layout`] measures, [`Paint`] draws.
//!
//! The C library works in two passes (`UiGc.paint`). Here the pass is the type: the calls that
//! are right in both passes (text, icons, ornaments: they measure, or measure and draw) are the
//! methods of [`Draw`], which both implement, so one layout function can serve both passes; the
//! calls that only draw (boxes, rules, fills, hatching) exist on [`Paint`] alone, so painting in
//! the layout pass does not compile.
use crate::types::*;
use crate::util::cstr;
use crate::voice::Voice;
use glassine_ui_sys as sys;
use std::os::raw::{c_char, c_double};

/// Once per process, before any text or icon; a text or icon call that comes first does it,
/// and later calls do nothing (`ui_draw_init`).
pub fn init() {
    // SAFETY: no arguments
    unsafe { sys::ui_draw_init() }
}

mod sealed {
    pub trait Pass {
        fn pass_context(&self) -> &cairo::Context;
        fn pass_voice(&self) -> crate::voice::Voice;
        fn pass_paints(&self) -> bool;
    }
}
use sealed::Pass;

fn gc<P: Pass + ?Sized>(p: &P) -> sys::UiGc {
    sys::UiGc { cr: p.pass_context().to_raw_none(), paint: p.pass_paints() as i32, t: p.pass_voice().raw() }
}

/// The calls of both passes. In a [`Layout`] they measure and answer; in a [`Paint`] they also draw.
pub trait Draw: sealed::Pass {
    /// The voice the context draws in.
    fn voice(&self) -> Voice { self.pass_voice() }
    /// The cairo context it draws on.
    fn context(&self) -> &cairo::Context { self.pass_context() }

    /// `ui_text`: text with its top-left at x, y (`align`: x is that edge or the centre);
    /// `max_width > 0` ellipsizes. Returns the width and the line height. Draws only in a [`Paint`].
    fn text(&self, font: &Font, s: &str, x: f64, y: f64, align: Align, max_width: f64, colour: u32) -> TextSize {
        let (s, mut h) = (cstr(s), 0.0);
        let mut g = gc(self);
        // SAFETY: g, the font and the string are valid for the call; h is a double
        let w = unsafe { sys::ui_text(&mut g, font.raw(), s.as_ptr(), x, y, align as i32, max_width, colour, &mut h) };
        TextSize { width: w, height: h }
    }
    /// `ui_text_w`: the width and line height of `s` in `font`.
    fn text_size(&self, font: &Font, s: &str) -> TextSize {
        let (s, mut h) = (cstr(s), 0.0);
        let mut g = gc(self);
        // SAFETY: as above
        let w = unsafe { sys::ui_text_w(&mut g, font.raw(), s.as_ptr(), &mut h) };
        TextSize { width: w, height: h }
    }
    /// `ui_text_wrap`: wrapped text in a `w`-wide column, at most `max_lines` lines (the last
    /// one ellipsized), line height `line_height` x the font size (0: the font's). Returns the height.
    fn text_wrap(&self, font: &Font, s: &str, x: f64, y: f64, w: f64, max_lines: i32, line_height: f64, colour: u32) -> f64 {
        let s = cstr(s);
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_text_wrap(&mut g, font.raw(), s.as_ptr(), x, y, w, max_lines, line_height, colour) }
    }
    /// `ui_icon`: an icon of the installed themes, `px` square, centred on cx, cy. False if
    /// there is no such icon, in the layout pass too.
    fn icon(&self, name: &str, px: f64, cx: f64, cy: f64, colour: u32) -> bool {
        let n = cstr(name);
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_icon(&mut g, n.as_ptr(), px, cx, cy, colour) != 0 }
    }
    /// `ui_icon_material`: an icon named as the design names it (Material Symbols).
    fn icon_material(&self, name: &str, px: f64, cx: f64, cy: f64, colour: u32) -> bool {
        let n = cstr(name);
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_icon_material(&mut g, n.as_ptr(), px, cx, cy, colour) != 0 }
    }
    /// `ui_decoration`: the voice's drawing for `use_`, or false where it declines (leave no
    /// room then; in the layout pass too).
    fn decoration(&self, use_: DecorationUse, pick: u32, x: f64, y: f64) -> bool {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_decoration(&mut g, use_ as i32, pick, x, y) != 0 }
    }
    /// `ui_divider`: an ornament in a line, `w` wide and [`DIVIDER_H`] high; false if declined.
    fn divider(&self, pick: u32, x: f64, y: f64, w: f64) -> bool {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_divider(&mut g, pick, x, y, w) != 0 }
    }
    /// `ui_underlay`: a faint drawing over the surface x, y, w, h with corners of radius r; draw
    /// it right after the surface's background. False if declined.
    fn underlay(&self, place: UnderlayPlace, pick: u32, x: f64, y: f64, w: f64, h: f64, r: f64) -> bool {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_underlay(&mut g, place as i32, pick, x, y, w, h, r) != 0 }
    }
}

/// `ui_decoration_size`: the room a decoration takes, or `None` when the voice declines.
pub fn decoration_size(voice: Voice, use_: DecorationUse, pick: u32) -> Option<(f64, f64)> {
    let (mut w, mut h) = (0.0 as c_double, 0.0 as c_double);
    // SAFETY: the voice is valid, w and h are doubles
    let ok = unsafe { sys::ui_decoration_size(voice.raw(), use_ as i32, pick, &mut w, &mut h) };
    (ok != 0).then_some((w, h))
}

/// The layout pass: measures, draws nothing.
pub struct Layout<'a> { cr: &'a cairo::Context, voice: Voice }

impl<'a> Layout<'a> {
    pub fn new(cr: &'a cairo::Context, voice: Voice) -> Layout<'a> { Layout { cr, voice } }
}
impl Pass for Layout<'_> {
    fn pass_context(&self) -> &cairo::Context { self.cr }
    fn pass_voice(&self) -> Voice { self.voice }
    fn pass_paints(&self) -> bool { false }
}
impl Draw for Layout<'_> {}

/// The paint pass: draws.
pub struct Paint<'a> { cr: &'a cairo::Context, voice: Voice }

impl<'a> Paint<'a> {
    pub fn new(cr: &'a cairo::Context, voice: Voice) -> Paint<'a> { Paint { cr, voice } }
    /// The layout pass on the same context and voice.
    pub fn layout(&self) -> Layout<'a> { Layout::new(self.cr, self.voice) }

    /// `ui_box`: a box with its background, border and rings.
    pub fn draw_box(&self, x: f64, y: f64, w: f64, h: f64, b: &BoxStyle) {
        let mut g = gc(self);
        // SAFETY: g and the box are valid for the call
        unsafe { sys::ui_box(&mut g, x, y, w, h, b.raw()) }
    }
    /// `ui_box_bg`: the box with another background.
    pub fn draw_box_bg(&self, x: f64, y: f64, w: f64, h: f64, b: &BoxStyle, bg: u32) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_box_bg(&mut g, x, y, w, h, b.raw(), bg) }
    }
    pub fn fill_rect(&self, x: f64, y: f64, w: f64, h: f64, colour: u32) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_fill_rect(&mut g, x, y, w, h, colour) }
    }
    pub fn rrect(&self, x: f64, y: f64, w: f64, h: f64, r: f64, colour: u32) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_rrect(&mut g, x, y, w, h, r, colour) }
    }
    pub fn stroke_rrect(&self, x: f64, y: f64, w: f64, h: f64, r: f64, line_width: f64, colour: u32, style: StrokeStyle) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_stroke_rrect(&mut g, x, y, w, h, r, line_width, colour, style as i32) }
    }
    /// `ui_hline`: a rule `lw` thick with its top at y; `lw <= 0` draws nothing.
    pub fn hline(&self, x: f64, y: f64, w: f64, lw: f64, colour: u32, style: RuleStyle) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_hline(&mut g, x, y, w, lw, colour, style as i32) }
    }
    /// `ui_hatch`: parallel lines inside a rounded rect (`angle` is a CSS gradient angle).
    pub fn hatch(&self, x: f64, y: f64, w: f64, h: f64, r: f64, angle: f64, lw: f64, step: f64, colour: u32) {
        let mut g = gc(self);
        // SAFETY: as above
        unsafe { sys::ui_hatch(&mut g, x, y, w, h, r, angle, lw, step, colour) }
    }
    /// `ui_icon_path`: an icon given as SVG path data in the design's 24-unit square, stroked
    /// `sw` thick (<= 0: 1.6), `px` square with its top-left at x, y.
    pub fn icon_path(&self, d: &str, x: f64, y: f64, px: f64, colour: u32, sw: f64) {
        let d = cstr(d);
        // SAFETY: the context and the string are valid
        unsafe { sys::ui_icon_path(self.cr.to_raw_none(), d.as_ptr() as *const c_char, x, y, px, colour, sw) }
    }
}
impl Pass for Paint<'_> {
    fn pass_context(&self) -> &cairo::Context { self.cr }
    fn pass_voice(&self) -> Voice { self.voice }
    fn pass_paints(&self) -> bool { true }
}
impl Draw for Paint<'_> {}
