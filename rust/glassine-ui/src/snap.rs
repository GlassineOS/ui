// SPDX-License-Identifier: GPL-2.0-or-later
//! Whole device pixels: for a program's own shapes (the library's calls snap themselves).
use glassine_ui_sys as sys;

/// `ui_dev_scale`: device px per logical px (x): the context's matrix times its target's device scale.
pub fn dev_scale(cr: &cairo::Context) -> f64 {
    // SAFETY: cr is a live context
    unsafe { sys::ui_dev_scale(cr.to_raw_none()) }
}
/// `ui_snap_x`: the nearest x on a device pixel edge.
pub fn snap_x(cr: &cairo::Context, x: f64) -> f64 {
    // SAFETY: as above
    unsafe { sys::ui_snap_x(cr.to_raw_none(), x) }
}
pub fn snap_y(cr: &cairo::Context, y: f64) -> f64 {
    // SAFETY: as above
    unsafe { sys::ui_snap_y(cr.to_raw_none(), y) }
}
/// `ui_snap_len`: the nearest length that is a whole number of device pixels, at least one for
/// `len > 0` (its sign kept; 0 stays 0).
pub fn snap_len(cr: &cairo::Context, len: f64) -> f64 {
    // SAFETY: as above
    unsafe { sys::ui_snap_len(cr.to_raw_none(), len) }
}
/// `ui_device_px`: a logical length in device pixels at a factor, rounded.
pub fn device_px(logical: f64, factor: f64) -> i32 {
    // SAFETY: plain numbers
    unsafe { sys::ui_device_px(logical, factor) }
}
