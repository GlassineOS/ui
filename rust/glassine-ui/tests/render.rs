// Acceptance: the same card through the binding and through the C library is the same image,
// pixel for pixel, for every voice and both schemes; the layout pass leaves the surface
// untouched and returns what the paint pass uses.
// SPDX-License-Identifier: GPL-2.0-or-later
#![forbid(unsafe_code)]
#[path = "../examples/common/card.rs"]
mod card;
mod common;

use common::{assert_lines, lock, n, reference, sections};
use glassine_ui::*;

/// The numbers the calls of both passes answer, named as tests/reference.c names them.
fn measure<D: Draw>(d: &D, log: &mut Vec<String>) {
    let v = d.voice();
    let mut rep = |what: &str, a: f64, b: f64| {
        let i = log.iter().filter(|l| !l.starts_with("height") && !l.starts_with("layout")).count();
        log.push(format!("{what}.{i} {} {}", n(a), n(b)));
    };
    let t = d.text(&v.name_font(), "Sample", 0.0, 0.0, Align::Left, 0.0, v.ink());
    rep("text", t.width, t.height);
    let t = d.text(&v.name_font(), LONG, 4.0, 4.0, Align::Centre, 40.0, v.ink());
    rep("text-maxw", t.width, t.height);
    let t = d.text_size(&v.head_font(), LONG);
    rep("text_w", t.width, t.height);
    rep("wrap", d.text_wrap(&v.n_body_font(), LONG, 0.0, 0.0, 150.0, 3, 1.4, v.ink()), 0.0);
    rep("wrap0", d.text_wrap(&v.n_body_font(), LONG, 0.0, 0.0, 100.0, 2, 0.0, v.ink()), 0.0);
    rep("icon", d.icon("document-edit-symbolic", 24.0, 20.0, 20.0, v.ink()) as i32 as f64, 0.0);
    rep("icon", d.icon("no-such-icon-xyz", 24.0, 20.0, 20.0, v.ink()) as i32 as f64, 0.0);
    rep("icon_material", d.icon_material("star", 24.0, 60.0, 20.0, v.ink()) as i32 as f64, 0.0);
    for (u, use_) in [DecorationUse::AccentSmall, DecorationUse::AccentMedium, DecorationUse::AccentLarge, DecorationUse::Fastener].into_iter().enumerate() {
        for pick in 0..3u32 {
            let size = decoration_size(v, use_, pick);
            let ok = size.is_some() as i32 as f64;
            let (w, h) = size.unwrap_or((-1.0, -1.0));
            rep("decoration_size", w, h);
            let drawn = d.decoration(use_, pick, 40.0 + 60.0 * u as f64, 100.0 + 20.0 * pick as f64);
            rep("decoration", drawn as i32 as f64, ok);
        }
    }
    for pick in 0..3u32 {
        rep("divider", d.divider(pick, 8.0, 230.0 + pick as f64, 200.0) as i32 as f64, 0.0);
    }
    for (pl, place) in [UnderlayPlace::Corner, UnderlayPlace::Centre, UnderlayPlace::Pattern].into_iter().enumerate() {
        rep("underlay", d.underlay(place, 1, 180.0, 60.0, 120.0, 80.0, 8.0) as i32 as f64, pl as f64);
    }
}

const LONG: &str = "The quick brown fox jumps over the lazy dog, and then reads the long sentence once more to be sure.";

fn coverage_card(cr: &cairo::Context, v: Voice, log: &mut Vec<String>) {
    let p = Paint::new(cr, v);
    p.fill_rect(0.0, 0.0, 360.0, 300.0, v.screen_bg());
    p.draw_box(8.0, 8.0, 150.0, 60.0, &v.card());
    p.draw_box_bg(166.0, 8.0, 90.0, 60.0, &v.btn(), v.accent());
    p.rrect(264.0, 8.0, 40.0, 24.0, 6.0, v.ink());
    p.stroke_rrect(264.0, 38.0, 40.0, 24.0, 6.0, 1.5, v.ink(), StrokeStyle::Solid);
    p.stroke_rrect(310.0, 8.0, 40.0, 24.0, 6.0, 1.5, v.ink(), StrokeStyle::Dashes);
    p.stroke_rrect(310.0, 38.0, 40.0, 24.0, 6.0, 1.5, v.ink(), StrokeStyle::ByHand);
    for (i, s) in [RuleStyle::Solid, RuleStyle::Dashes, RuleStyle::Dots, RuleStyle::Squiggle, RuleStyle::Pencil].into_iter().enumerate() {
        p.hline(8.0, 76.0 + 14.0 * i as f64, 160.0, 2.0, v.ink(), s);
    }
    p.hatch(180.0, 76.0, 80.0, 60.0, 8.0, 135.0, 1.0, 6.0, v.ink());
    p.text(&v.name_font(), "Left", 8.0, 150.0, Align::Left, 0.0, v.ink());
    p.text(&v.name_font(), "Centre", 180.0, 150.0, Align::Centre, 0.0, v.ink());
    p.text(&v.name_font(), "Right", 352.0, 150.0, Align::Right, 0.0, v.ink());
    p.text(&v.name_font(), LONG, 8.0, 172.0, Align::Left, 60.0, v.ink());
    p.text_wrap(&v.n_body_font(), LONG, 8.0, 196.0, 160.0, 3, 1.4, v.ink());
    p.text_wrap(&v.n_body_font(), LONG, 180.0, 196.0, 170.0, 2, 0.0, v.ink());
    let (bold, big) = (v.lbl().with_weight(700), v.lbl().with_px(18.0));
    p.text(&bold, "Label", 8.0, 260.0, Align::Left, 0.0, v.lbl_c());
    p.text(&big, "Label", 140.0, 260.0, Align::Left, 0.0, v.lbl_c());
    p.icon_path("M4 12 L20 12 M12 4 L12 20", 90.0, 273.0, 24.0, v.ink(), 0.0);
    p.icon_path("M4 4 h16 v16 H4 Z", 120.0, 273.0, 24.0, v.ink(), 2.0);
    measure(&p, log);
    let i = log.iter().filter(|l| !l.starts_with("height")).count();
    log.push(format!("font.{i} {} {}", n(bold.drawn_px() as f64), n(big.drawn_px() as f64)));
}

fn render(w: i32, h: i32, scale: f64, f: impl FnOnce(&cairo::Context)) -> Vec<u8> {
    let mut s = cairo::ImageSurface::create(cairo::Format::ARgb32, w, h).unwrap();
    {
        let cr = cairo::Context::new(&s).unwrap();
        cr.scale(scale, scale);
        f(&cr);
    }
    s.flush();
    let v = s.data().unwrap().to_vec();
    v
}

fn c_raw(dir: &std::path::Path, tag: &str) -> Vec<u8> { std::fs::read(dir.join(format!("{tag}.raw"))).unwrap() }

fn assert_pixels(tag: &str, rust: &[u8], c: &[u8], stride: usize) {
    assert_eq!(rust.len(), c.len(), "{tag}: size");
    if let Some(i) = rust.iter().zip(c).position(|(a, b)| a != b) {
        let diff = rust.iter().zip(c).filter(|(a, b)| a != b).count();
        panic!("{tag}: {diff} bytes differ, the first at x {} y {} (rust {:02x}, c {:02x})", (i % stride) / 4, i / stride, rust[i], c[i]);
    }
}

#[test]
fn cards_are_the_same_image_as_the_c_library() {
    let _g = lock();
    init();
    let dir = common::tmp("cards");
    let out = reference(&["cards", dir.to_str().unwrap()]);
    let secs = sections(&out);
    let mut compared = 0;
    for name in voices().iter().map(|v| v.name()) {
        for scheme in ["eink", "paper"] {
            let v = voice_in(name, scheme);
            assert_eq!(v.scheme(), scheme);
            let mut check = |card: &str, w: i32, h: i32, scale: f64, f: &dyn Fn(&cairo::Context, &mut Vec<String>)| {
                let tag = format!("{card}-{name}-{scheme}");
                let mut log = Vec::new();
                let px = render(w, h, scale, |cr| f(cr, &mut log));
                assert_pixels(&tag, &px, &c_raw(&dir, &tag), w as usize * 4);
                assert_lines(&tag, &log, &secs[&tag]);
                compared += 1;
            };
            let settings = |cr: &cairo::Context, log: &mut Vec<String>| log.push(format!("height {}", n(card::settings_screen(cr, v))));
            check("settings", 360, 260, 1.0, &settings);
            check("settings-metrics", 360, 260, 1.0, &|cr, log| {
                metrics_voice(v, 0.3, 1.25);
                settings(cr, log);
                metrics_set(Metrics { mm_per_px: 0.0, text_factor: 1.0, body_px: 0.0, row_px: 0.0 });
            });
            check("settings-x1.6", 576, 416, 1.6, &settings);
            check("coverage", 360, 300, 1.0, &|cr, log| coverage_card(cr, v, log));
            check("coverage-x1.6", 576, 480, 1.6, &|cr, log| coverage_card(cr, v, log));
        }
    }
    assert_eq!(compared, 4 * 2 * 5);
}

#[test]
fn the_layout_pass_draws_nothing_and_gives_the_heights_the_paint_pass_uses() {
    let _g = lock();
    init();
    let out = reference(&["cards", common::tmp("cards-layout").to_str().unwrap()]);
    let secs = sections(&out);
    for name in voices().iter().map(|v| v.name()) {
        for scheme in ["eink", "paper"] {
            let v = voice_in(name, scheme);
            // the layout pass on a clean surface: nothing is drawn
            let mut layout = Vec::new();
            let s = cairo::ImageSurface::create(cairo::Format::ARgb32, 360, 300).unwrap();
            measure(&Layout::new(&cairo::Context::new(&s).unwrap(), v), &mut layout);
            s.flush();
            let mut s = s;
            assert!(s.data().unwrap().iter().all(|&b| b == 0), "{name}/{scheme}: the layout pass drew");
            // the paint pass gives the same numbers
            let mut paint = Vec::new();
            let s2 = cairo::ImageSurface::create(cairo::Format::ARgb32, 360, 300).unwrap();
            measure(&Paint::new(&cairo::Context::new(&s2).unwrap(), v), &mut paint);
            assert_eq!(layout, paint, "{name}/{scheme}: layout and paint answer differently");
            // and the C library's layout pass the same
            let c = &secs[&format!("layout-{name}-{scheme}")];
            let (c_log, untouched): (Vec<&&str>, Vec<&&str>) = c.iter().partition(|l| !l.starts_with("layout-untouched"));
            assert_eq!(untouched, [&"layout-untouched.x 1"]);
            assert_lines(&format!("layout {name}/{scheme}"), &layout, &c_log.iter().map(|l| **l).collect::<Vec<&str>>());
            // the card's height: the settings card sizes itself with the layout pass
            let h = render(360, 260, 1.0, |cr| { card::settings_screen(cr, v); });
            assert!(h.iter().any(|&b| b != 0));
        }
    }
}

#[test]
fn a_context_that_is_not_a_surface_of_this_size_still_measures() {
    let _g = lock();
    let s = cairo::ImageSurface::create(cairo::Format::ARgb32, 1, 1).unwrap();
    let cr = cairo::Context::new(&s).unwrap();
    let v = voice("white");
    let l = Layout::new(&cr, v);
    assert!(l.text_size(&v.name_font(), "Sample").width > 10.0);
    assert_eq!(l.text_size(&v.name_font(), "").width, 0.0);
    assert!(l.text_wrap(&v.n_body_font(), "a b c d e f g h i j k l m n o p", 0.0, 0.0, 20.0, 0, 0.0, 0) > 0.0);
}
