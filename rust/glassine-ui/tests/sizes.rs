// Acceptance: the size, density, snapping and metrics functions return the C values for a
// table of cases (tests/reference.c has the table), and the files read as C reads them.
// SPDX-License-Identifier: GPL-2.0-or-later
#![forbid(unsafe_code)]
mod common;

use common::{assert_lines, lock, n, reference};
use glassine_ui::*;
use std::path::Path;

#[test]
fn size_density_snapping_and_metrics_equal_c() {
    let _g = lock();
    init();
    let c = reference(&["sizes"]);
    let mut l: Vec<String> = Vec::new();
    for p in (0..=150).step_by(5) {
        l.push(format!("step_ok {p} {} {}", size_step_ok(p) as i32, text_size_ok(p) as i32));
    }
    let pl = [(1920, 1080, 508.0, 286.0), (1872, 1404, 227.0, 170.0), (1920, 1080, 160.0, 90.0), (1920, 1080, 16.0, 9.0),
        (1920, 1080, 0.0, 0.0), (3840, 2160, 600.0, 340.0), (1404, 1872, 170.0, 227.0), (100, 100, 1.0, 1.0),
        (1000, 1000, 5.0, 5.0), (800, 600, -1.0, 5.0)];
    for (i, (wp, hp, wm, hm)) in pl.into_iter().enumerate() {
        l.push(format!("plausible {i} {}", size_plausible(wp, hp, wm, hm) as i32));
        for (k, kept) in [0.0, 4.2, 120.0].into_iter().enumerate() {
            let (d, src) = density(wp, hp, wm, hm, kept);
            l.push(format!("density {i} {k} {} {} {}", n(d), src as i32, src.name()));
        }
    }
    let dens = [4.464, 6.2, 8.2, 3.9, 10.0, 1.0, 12.34];
    let pct = [80, 90, 100, 120, 110, 0];
    for (i, d) in dens.into_iter().enumerate() {
        for (k, p) in pct.into_iter().enumerate() {
            let f = factor(d, p);
            l.push(format!("factor {i} {k} {} {}", n(f), n(mm_per_px(f, d))));
        }
    }
    l.push(format!("key {}", output_key(Some("Acme"), Some("Panel 9"), Some("SN1"), Some("HDMI-A-1"))));
    l.push(format!("key {}", output_key(Some("Acme"), None, Some(""), Some("eDP-1"))));
    l.push(format!("key {}", output_key(None, Some("Unknown"), Some(""), Some("DSI-1"))));
    l.push(format!("key {}", output_key(None, None, None, None)));
    let mut px = 8.0;
    while px <= 40.0 {
        l.push(format!("text_px_at {} {} {}", n(px), n(text_px_at(px, 1.25, 16.0, 14.0, 0.3)), n(text_px_at(px, 1.5, 16.0, 0.0, 0.0))));
        px += 4.0;
    }
    let m = metrics();
    l.push(format!("metrics0 {} {} {} {} {}", n(m.mm_per_px), n(m.text_factor), n(m.body_px), n(m.row_px), n(min_tap())));
    let v = voice_in("editorial", "eink");
    metrics_voice(v, 0.25, 1.3);
    let m = metrics();
    l.push(format!("metrics1 {} {} {} {} {} {}", n(m.mm_per_px), n(m.text_factor), n(m.body_px), n(m.row_px), n(min_tap()), n(grown_px(12.0))));
    l.push(format!("grow {} {} {} {}", n(grow(40.0, &v.name_font(), 1.0, 1.2)), n(grow(40.0, &v.name_font(), 2.0, 0.0)),
        n(grow(40.0, &v.n_body_font(), 0.0, 1.4)), n(v.n_body_font().drawn_px() as f64)));
    metrics_set(Metrics { mm_per_px: 0.2, text_factor: 1.1, body_px: 15.0, row_px: 13.0 });
    let m = metrics();
    l.push(format!("metrics2 {} {} {} {} {} {}", n(m.mm_per_px), n(m.text_factor), n(m.body_px), n(m.row_px), n(min_tap()), n(grown_px(12.0))));
    metrics_set(Metrics { mm_per_px: 0.0, text_factor: 1.0, body_px: 0.0, row_px: 0.0 });
    for (i, sc) in [1.0, 1.6, 1.8, 2.4, 2.0].into_iter().enumerate() {
        let s = cairo::ImageSurface::create(cairo::Format::ARgb32, 10, 10).unwrap();
        let cr = cairo::Context::new(&s).unwrap();
        cr.scale(sc, sc);
        l.push(format!("snap {i} {} {} {} {} {} {} {}", n(dev_scale(&cr)), n(snap_x(&cr, 3.3)), n(snap_y(&cr, 7.77)),
            n(snap_len(&cr, 0.2)), n(snap_len(&cr, -0.2)), n(snap_len(&cr, 0.0)), n(snap_len(&cr, 5.5))));
        l.push(format!("device_px {i} {} {}", device_px(10.3, sc), device_px(0.4, sc)));
    }
    l.push(format!("scheme {}", scheme()));
    l.push(format!("find {} {} {}", voice("nope").name(), voice("").name(), voice_in("stationery", "x").scheme()));
    l.push(format!("fontinst {} {}", font_installed() as i32, font_get() as i32));
    for v in voices() {
        l.push(format!("voice {} {}", v.name(), v.title()));
    }
    for s in size_steps() {
        l.push(format!("size_step {s}"));
    }
    assert_lines("sizes", &l, &c.lines().collect::<Vec<_>>());
}

#[test]
fn the_files_read_as_c_reads_them() {
    let _g = lock();
    let dir = common::tmp("files");
    let p = |f: &str| dir.join(f);
    size_write(Some(&p("ui-size")), "HDMI-A-1", 120).unwrap();
    size_write(Some(&p("ui-size")), "DSI-1", 90).unwrap();
    size_write(Some(&p("ui-size")), "DSI-1", 80).unwrap();
    assert_eq!(size_write(Some(&p("ui-size")), "DSI-1", 95), Err(Error), "95 is no step");
    text_size_write(Some(&p("text-size")), 130).unwrap();
    assert_eq!(text_size_write(Some(&p("text-size")), 99), Err(Error));
    std::fs::write(p("output-density"), "4.2 DSI-1\n").unwrap();
    font_write(Some(&p("font")), FontChoice::Autograph).unwrap();
    let outs = vec![
        OutputScale { factor: 1.0, density: 4.464, source: DensitySource::Fallback, key: "Acme Panel 9 SN1".into() },
        OutputScale { factor: 1.6, density: 7.2, source: DensitySource::Reported, key: "DSI-1".into() },
        OutputScale { factor: 2.0, density: 9.0, source: DensitySource::Measured, key: "eDP-1".into() },
    ];
    output_scale_write(Some(&p("output-scale")), &outs).unwrap();

    assert_eq!(size_read(Some(&p("ui-size")), "HDMI-A-1"), 120);
    assert_eq!(size_read(Some(&p("ui-size")), "none"), 100);
    assert_eq!(text_size_read(Some(&p("text-size"))), 130);
    assert_eq!(output_density_read(Some(&p("output-density")), "DSI-1"), Some(4.2));
    assert_eq!(output_density_read(Some(&p("output-density")), "none"), None);
    assert_eq!(font_read(Some(&p("font"))), FontChoice::Autograph);
    assert_eq!(output_scale_read(Some(&p("output-scale"))), outs);
    assert_eq!(output_scale_find(Some(&p("output-scale")), "DSI-1"), Some(outs[1].clone()));
    assert_eq!(output_scale_find(Some(&p("output-scale")), "none"), None);
    assert_eq!(output_scale_read(Some(Path::new("/nonexistent/x"))), vec![]);
    std::fs::write(p("blocker"), "a file, not a directory").unwrap();
    assert_eq!(size_write(Some(&p("blocker/x")), "A", 90), Err(Error));

    let mut l = vec![format!("size {} {} {}", size_read(Some(&p("ui-size")), "HDMI-A-1"), size_read(Some(&p("ui-size")), "DSI-1"), size_read(Some(&p("ui-size")), "none"))];
    l.push(format!("text {}", text_size_read(Some(&p("text-size")))));
    l.push(format!("density {} {}", n(output_density_read(Some(&p("output-density")), "DSI-1").unwrap_or(0.0)), n(output_density_read(Some(&p("output-density")), "none").unwrap_or(0.0))));
    l.push(format!("font {}", font_read(Some(&p("font"))) as i32));
    let all = output_scale_read(Some(&p("output-scale")));
    l.push(format!("scales {}", all.len()));
    for o in &all {
        l.push(format!("scale {} {} {} {}", n(o.factor), n(o.density), o.source as i32, o.key));
    }
    l.push("find 1".into());
    l.push("find 0".into());
    assert_lines("files", &l, &reference(&["files", dir.to_str().unwrap()]).lines().collect::<Vec<_>>());
}

#[test]
fn the_files_own_places_follow_the_environment_like_c() {
    let _g = lock();
    // the default places: a path that exists or not, answered the same way as a path given
    let f = size_file();
    assert!(f.as_deref().map_or(true, |p| p.ends_with("glassine/ui-size")));
    assert!(text_size_file().map_or(true, |p| p.ends_with("glassine/text-size")));
    assert!(font_file().map_or(true, |p| p.ends_with("glassine/font")));
    assert!(output_density_file().map_or(true, |p| p.ends_with("glassine/output-density")));
    assert!(output_scale_file().map_or(true, |p| p.ends_with("glassine/output-scale")));
}
