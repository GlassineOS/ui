// SPDX-License-Identifier: GPL-2.0-or-later
//! Draw in the GlassineOS voices from Rust, on a cairo context.
//!
//! Contract: Rust API, version 1 ([`API`]); it follows the C API's major version
//! (`GLASSINE_UI_API`), and draws through libglassine-ui itself, so a Rust program draws exactly
//! what a C program draws. No call here needs `unsafe` in the caller.
//!
//! ```no_run
//! use glassine_ui::{voice, Align, Draw, Layout, Paint};
//! let surface = cairo::ImageSurface::create(cairo::Format::ARgb32, 240, 80).unwrap();
//! let cr = cairo::Context::new(&surface).unwrap();
//! let v = voice("editorial");
//! let h = Layout::new(&cr, v).text_size(&v.name_font(), "Hello").height; // layout pass: draws nothing
//! let p = Paint::new(&cr, v);
//! p.fill_rect(0.0, 0.0, 240.0, 80.0, v.screen_bg());
//! p.text(&v.name_font(), "Hello", 12.0, 12.0, Align::Left, 0.0, v.ink());
//! # let _ = h;
//! ```
//!
//! The fields of a [`Voice`] are read by the C field names in snake case (`screenBg` →
//! `screen_bg()`, `lblC` → `lbl_c()`, `ngrooveRing` → `ngroove_ring()`).

mod content;
mod draw;
mod size;
mod snap;
mod types;
mod util;
mod voice;
mod voice_fields;

pub use content::{Content, Frame};
pub use draw::{decoration_size, init, Draw, Layout, Paint};
pub use size::*;
pub use snap::{dev_scale, device_px, snap_len, snap_x, snap_y};
pub use types::*;
pub use voice::{scheme, voice, voice_in, voices, Voice};
/// The C field name of every `Voice` accessor, in the struct's order.
pub use voice_fields::ACCESSOR_FIELDS;

/// The Rust API version of this crate; it follows the C API's major version.
pub const API: u32 = 1;
