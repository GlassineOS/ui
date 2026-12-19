// SPDX-License-Identifier: GPL-2.0-or-later
//! The value types of the drawing: fonts, boxes, rings, and the small enums of the calls.
use crate::util::static_str;
use glassine_ui_sys as sys;
use std::ffi::CStr;

/// Where `x` of a text is: its left edge, its centre, or its right edge.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Align { Left = 0, Centre = 1, Right = 2 }

/// What a font does to the letters (`UI_CASE_*`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum TextCase { None = 0, Upper = 1, Lower = 2 }

/// The style of a rule (`ui_hline`'s `dashed`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RuleStyle { Solid = 0, Dashes = 1, Dots = 2, Squiggle = 3, Pencil = 4 }

/// The style of a stroked rounded rectangle (`ui_stroke_rrect`'s `dashed`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum StrokeStyle { Solid = 0, Dashes = 1, ByHand = 2 }

/// What a decoration is for (`UI_ACCENT_*`, `UI_FASTENER`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum DecorationUse { AccentSmall = 0, AccentMedium = 1, AccentLarge = 2, Fastener = 3 }

/// Where an underlay goes (`UI_UNDERLAY_*`).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum UnderlayPlace { Corner = 0, Centre = 1, Pattern = 2 }

/// The height of a fastener's room (`UI_FASTENER_H`).
pub const FASTENER_H: i32 = sys::UI_FASTENER_H;
/// The height of a divider (`UI_DIVIDER_H`).
pub const DIVIDER_H: i32 = sys::UI_DIVIDER_H;
/// A radius of 50% in a box (`UI_HALF`).
pub const HALF: f32 = sys::UI_HALF;
/// Colours of the E-ink scheme that every voice shares; programs take them from the voice
/// (`paper`, `rule`, `dim`, `highlight`) instead.
pub const RULE: u32 = sys::UI_RULE;
pub const DIM: u32 = sys::UI_DIM;
pub const PAPER: u32 = sys::UI_PAPER;
pub const HIGHLIGHT: u32 = sys::UI_HIGHLIGHT;
/// `UI_RGB`: an opaque colour from 0xRRGGBB.
pub const fn rgb(x: u32) -> u32 { sys::UI_RGB(x) }

/// A text style. Readable like the C `UiFont`; a font comes from a voice, or from
/// [`Font::custom`] with a family name that lives for the whole program.
#[derive(Clone, Copy)]
pub struct Font(sys::UiFont);

impl Font {
    pub(crate) fn from_raw(f: sys::UiFont) -> Font { Font(f) }
    pub(crate) fn raw(&self) -> &sys::UiFont { &self.0 }

    /// A font of its own: `family` as fontconfig names it.
    pub fn custom(family: &'static CStr, weight: i32, italic: bool, px: f32, smallcaps: bool, letter_spacing_em: f32, case: TextCase) -> Font {
        Font(sys::UiFont {
            family: family.as_ptr(), weight, italic: italic as i32, px, smallcaps: smallcaps as i32,
            ls: letter_spacing_em, tcase: case as i32,
        })
    }
    pub fn family(&self) -> &'static str { static_str(self.0.family) }
    pub fn weight(&self) -> i32 { self.0.weight }
    pub fn italic(&self) -> bool { self.0.italic != 0 }
    /// The design size in logical px (before the text size grows it).
    pub fn px(&self) -> f32 { self.0.px }
    pub fn smallcaps(&self) -> bool { self.0.smallcaps != 0 }
    /// Letter spacing in em.
    pub fn letter_spacing(&self) -> f32 { self.0.ls }
    pub fn case(&self) -> TextCase {
        match self.0.tcase { sys::UI_CASE_UPPER => TextCase::Upper, sys::UI_CASE_LOWER => TextCase::Lower, _ => TextCase::None }
    }
    /// `ui_font_with`: this font in another weight.
    pub fn with_weight(&self, weight: i32) -> Font {
        // SAFETY: the pointer is to a live UiFont
        Font(unsafe { sys::ui_font_with(&self.0, weight) })
    }
    /// `ui_font_px`: this font at another design size.
    pub fn with_px(&self, px: f32) -> Font {
        // SAFETY: as above
        Font(unsafe { sys::ui_font_px(&self.0, px) })
    }
    /// `ui_text_px`: the size it is drawn at with the process's metrics.
    pub fn drawn_px(&self) -> f32 {
        // SAFETY: as above
        unsafe { sys::ui_text_px(&self.0) }
    }
}

impl std::fmt::Debug for Font {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Font({:?} {} {}px)", self.family(), self.weight(), self.px())
    }
}

/// One ring of a box: an unblurred ring or offset, drawn as a flat fill.
#[derive(Clone, Copy)]
#[repr(transparent)]
pub struct Ring(sys::UiRing);

impl Ring {
    pub(crate) fn slice(all: &[sys::UiRing], n: i32) -> &[Ring] {
        let n = (n.max(0) as usize).min(all.len());
        // SAFETY: Ring is a transparent wrapper of UiRing
        unsafe { std::slice::from_raw_parts(all.as_ptr() as *const Ring, n) }
    }
    pub fn x(&self) -> f32 { self.0.x }
    pub fn y(&self) -> f32 { self.0.y }
    pub fn spread(&self) -> f32 { self.0.spread }
    pub fn colour(&self) -> u32 { self.0.c }
    /// 0 outside, 1 inside, 2 a line round the box drawn by hand.
    pub fn inset(&self) -> i32 { self.0.inset }
}

impl std::fmt::Debug for Ring {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Ring({} {} {} {:#010x} {})", self.x(), self.y(), self.spread(), self.colour(), self.inset())
    }
}

/// A box: background, border, corner radii and rings.
#[derive(Clone, Copy)]
pub struct BoxStyle(sys::UiBox);

impl BoxStyle {
    pub(crate) fn from_raw(b: sys::UiBox) -> BoxStyle { BoxStyle(b) }
    pub(crate) fn raw(&self) -> &sys::UiBox { &self.0 }
    pub fn bg(&self) -> u32 { self.0.bg }
    pub fn border_width(&self) -> f32 { self.0.bw }
    pub fn border_colour(&self) -> u32 { self.0.bc }
    /// 0 solid, 1 dashed, 2 drawn by hand.
    pub fn dashed(&self) -> i32 { self.0.dashed }
    /// Top left, top right, bottom right, bottom left; [`HALF`] = 50%.
    pub fn radii(&self) -> [f32; 4] { self.0.r }
    /// In CSS order: the first is on top.
    pub fn rings(&self) -> &[Ring] { Ring::slice(&self.0.ring, self.0.nring) }
}

impl std::fmt::Debug for BoxStyle {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "BoxStyle(bg {:#010x}, border {} {:#010x})", self.bg(), self.border_width(), self.border_colour())
    }
}

/// What `text` and `text_size` measured: the width, and the height of a line.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct TextSize { pub width: f64, pub height: f64 }
