// SPDX-License-Identifier: GPL-2.0-or-later
// A settings-style card in a voice: a title with an icon, wrapped text, a rule and a toggle.
// Shared by the example and the tests (tests/reference.c draws the same calls in C).
use glassine_ui::{Align, Draw, Layout, Paint, RuleStyle, Voice};

const TEXT: &str = "Warm light for reading at night, set by the clock and kept after a restart.";

/// What is drawn in both passes (text and icon); returns the bottom of it.
fn content<D: Draw>(d: &D, x: f64, y: f64, w: f64) -> f64 {
    let v = d.voice();
    d.icon("weather-clear-symbolic", 20.0, x + 10.0, y + 12.0, v.ink());
    let t = d.text(&v.name_font(), "Frontlight", x + 28.0, y, Align::Left, w - 28.0, v.ink());
    let y = y + t.height.max(24.0) + 6.0;
    y + d.text_wrap(&v.n_body_font(), TEXT, x, y, w, 3, 1.4, v.sub())
}

/// Draws the card with its top-left at x, y, w wide; returns its height.
pub fn settings_card(cr: &cairo::Context, v: Voice, x: f64, y: f64, w: f64) -> f64 {
    let pad = 16.0;
    let (ix, iw) = (x + pad, w - 2.0 * pad);
    let h = content(&Layout::new(cr, v), ix, y + pad, iw) - y + pad + 40.0; // the layout pass draws nothing
    let p = Paint::new(cr, v);
    p.draw_box(x, y, w, h, &v.card());
    let bottom = content(&p, ix, y + pad, iw);
    p.hline(ix, bottom + 8.0, iw, f64::from(v.sep_w()).max(1.0), v.sep_c(), RuleStyle::Solid);
    p.text(&v.name_font(), "Night mode", ix, bottom + 20.0, Align::Left, 0.0, v.ink());
    p.draw_box(x + w - pad - 48.0, bottom + 18.0, 48.0, 24.0, &v.tog_on());
    h
}

/// The whole 360 x 260 image of the example: the screen in the voice's colour with the card on it.
pub fn settings_screen(cr: &cairo::Context, v: Voice) -> f64 {
    Paint::new(cr, v).fill_rect(0.0, 0.0, 360.0, 260.0, v.screen_bg());
    settings_card(cr, v, 12.0, 12.0, 336.0)
}
