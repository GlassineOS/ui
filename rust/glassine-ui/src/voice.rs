// SPDX-License-Identifier: GPL-2.0-or-later
//! The voices.
use crate::util::cstr;
use glassine_ui_sys as sys;

/// One voice: an immutable view of the library's table. Its fields are read with the
/// accessors of `voice_fields.rs`, named like the C fields and the voice data in snake case
/// (`screenBg` is `screen_bg()`); colours are 0xAARRGGBB, 0 = transparent.
#[derive(Clone, Copy)]
pub struct Voice(&'static sys::UiVoice);

// SAFETY: the voice tables are constant for the life of the process
unsafe impl Send for Voice {}
unsafe impl Sync for Voice {}

impl Voice {
    pub(crate) fn from_ptr(p: *const sys::UiVoice) -> Voice {
        assert!(!p.is_null());
        // SAFETY: the library gives pointers into its constant tables
        Voice(unsafe { &*p })
    }
    pub(crate) fn raw(&self) -> &'static sys::UiVoice { self.0 }
}

impl PartialEq for Voice {
    /// By name and scheme (two calls give the same pointer, but `voices()` lists the E-ink ones).
    fn eq(&self, o: &Voice) -> bool { self.name() == o.name() && self.scheme() == o.scheme() }
}
impl Eq for Voice {}

impl std::fmt::Debug for Voice {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "Voice({}, {})", self.name(), self.scheme())
    }
}

/// `ui_scheme`: the scheme of this machine's display, `"paper"` or `"eink"`.
pub fn scheme() -> &'static str {
    // SAFETY: no arguments
    crate::util::static_str(unsafe { sys::ui_scheme() })
}

/// `ui_voice_find`: the voice called `name` in the display's scheme; unknown names give White.
pub fn voice(name: &str) -> Voice {
    let n = cstr(name);
    // SAFETY: n is a C string
    Voice::from_ptr(unsafe { sys::ui_voice_find(n.as_ptr()) })
}

/// `ui_voice_in`: the voice in the scheme named (`"paper"`; any other name gives `"eink"`).
pub fn voice_in(name: &str, scheme: &str) -> Voice {
    let (n, s) = (cstr(name), cstr(scheme));
    // SAFETY: C strings
    Voice::from_ptr(unsafe { sys::ui_voice_in(n.as_ptr(), s.as_ptr()) })
}

/// `ui_voices`: every voice, in the E-ink scheme, for their names and titles.
pub fn voices() -> Vec<Voice> {
    // SAFETY: ui_voices has ui_nvoices entries
    unsafe {
        let n = sys::ui_nvoices as usize;
        (0..n).map(|i| Voice::from_ptr(*sys::ui_voices.as_ptr().add(i))).collect()
    }
}
