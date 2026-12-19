// The voices: the table, the fallback, and one accessor for every field of the C struct.
// SPDX-License-Identifier: GPL-2.0-or-later
use glassine_ui::*;

#[test]
fn the_voices_and_the_fallback() {
    assert_eq!(API, 1);
    let all = voices();
    assert_eq!(all.iter().map(|v| v.name()).collect::<Vec<_>>(), ["white", "editorial", "stationery", "scrapbook"]);
    assert_eq!(all.iter().map(|v| v.title()).collect::<Vec<_>>(), ["White", "Editorial", "Stationery", "Scrapbook"]);
    assert_eq!(voice_in("stationery", "eink").name(), "stationery");
    assert_eq!(voice_in("nope", "eink").name(), "white");
    assert_eq!(voice_in("", "paper").name(), "white");
    assert_eq!(voice_in("editorial", "paper").scheme(), "paper");
    assert_eq!(voice_in("editorial", "anything").scheme(), "eink");
    assert_eq!(voice_in("editorial", "eink"), voices()[1]);
    assert_ne!(voice_in("editorial", "eink"), voice_in("editorial", "paper"));
    assert!(["eink", "paper"].contains(&scheme()));
    assert_eq!(voice("white").scheme(), scheme());
    assert_eq!(voice("name\0cut").name(), "white", "a NUL ends the name, as in C");
}

#[test]
fn every_field_has_an_accessor() {
    // the generated accessors name exactly the C struct's fields (motifs is opaque)
    let fields: Vec<&str> = glassine_ui_sys::UiVoice::LAYOUT.fields.iter().map(|f| f.0).filter(|n| *n != "motifs").collect();
    assert_eq!(ACCESSOR_FIELDS, fields.as_slice());
}

#[test]
fn accessors_read_the_voices_values() {
    let v = voice_in("white", "eink");
    assert_eq!((v.rule(), v.dim(), v.paper(), v.highlight()), (RULE, DIM, PAPER, HIGHLIGHT));
    assert_eq!(v.screen_bg() >> 24, 0xff);
    assert_eq!(v.name_font().family().is_empty(), false);
    assert!(v.name_font().px() > 4.0 && v.body_px() > 4.0 && v.row_px() > 4.0 && v.sub_px() > 4.0);
    assert!(v.card().radii().len() == 4 && v.card().rings().len() <= 8);
    assert!(v.groove_ring().len() as i32 == v.ngroove_ring());
    assert_eq!(v.decor_hue().len(), 7);
    assert!(!v.q_title_is_missing());
    let b = v.lbl().with_weight(700);
    assert_eq!((b.weight(), b.family()), (700, v.lbl().family()));
    assert_eq!(v.lbl().with_px(30.0).px(), 30.0);
    let own = Font::custom(c"Sans", 400, true, 12.0, false, 0.1, TextCase::Upper);
    assert_eq!((own.family(), own.italic(), own.case(), own.letter_spacing()), ("Sans", true, TextCase::Upper, 0.1));
    for v in voices() {
        for u in [DecorationUse::AccentSmall, DecorationUse::AccentLarge, DecorationUse::Fastener] {
            if let Some((w, h)) = decoration_size(v, u, 1) {
                assert!(w > 0.0 && h > 0.0);
            }
        }
    }
}

trait Missing { fn q_title_is_missing(&self) -> bool; }
impl Missing for Voice { fn q_title_is_missing(&self) -> bool { self.qs_title().is_empty() } }

#[test]
fn content_pacing_follows_the_rule() {
    let mut c = Content::new();
    assert_eq!(c.frame(true), Frame::None);
    c.page();
    assert_eq!(c.frame(true), Frame::Page);
    assert_eq!(c.frame(true), Frame::None, "each holds one frame");
    c.step();
    c.page();
    assert_eq!(c.frame(true), Frame::Page, "a page wins over a step");
    c.step();
    assert_eq!(c.frame(true), Frame::Motion);
    c.step();
    c.end();
    assert_eq!(c.frame(true), Frame::None, "the movement ended: its result is no step");
    c.page();
    assert_eq!(c.frame(false), Frame::None, "a frame that is not sent drops it");
    assert_eq!(c.frame(true), Frame::None);
}
