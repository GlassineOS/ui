// SPDX-License-Identifier: GPL-2.0-or-later
//! Draws a settings-style card of every voice, in both schemes, to PNG files:
//! `cargo run --example cards -- [DIR]` (default: the current directory).
//! Needs the library installed (PKG_CONFIG_PATH for an uninstalled one).
#![forbid(unsafe_code)]
#[path = "common/card.rs"]
mod card;

use glassine_ui::{init, voice_in, voices};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let dir = std::path::PathBuf::from(std::env::args().nth(1).unwrap_or_else(|| ".".into()));
    std::fs::create_dir_all(&dir)?;
    init();
    for name in voices().iter().map(|v| v.name()) {
        for scheme in ["eink", "paper"] {
            let v = voice_in(name, scheme);
            let surface = cairo::ImageSurface::create(cairo::Format::ARgb32, 360, 260)?;
            let cr = cairo::Context::new(&surface)?;
            let h = card::settings_screen(&cr, v);
            let path = dir.join(format!("card-{name}-{scheme}.png"));
            surface.write_to_png(&mut std::fs::File::create(&path)?)?;
            println!("{} ({h} px high)", path.display());
        }
    }
    Ok(())
}
