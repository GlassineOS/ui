// SPDX-License-Identifier: GPL-2.0-or-later
//! What a frame is, for a panel that chooses its refresh by it (`UiContent`).
use glassine_ui_sys as sys;

/// What a frame is: the values of `glassine_ink_surface_v1.set_content`.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Frame {
    /// Says nothing: shown as before.
    None = 0,
    /// The answer to a tap that changes the picture: shown once and exact.
    Page = 1,
    /// A step of a movement the program drives: shown fast.
    Motion = 2,
}

/// The rule's state: what the next frame is. Each answer holds for one frame; a page wins over a step.
#[derive(Clone, Copy, Debug, Default)]
pub struct Content(i32);

impl Content {
    pub fn new() -> Content { Content(0) }
    /// `ui_content_page`: the next frame answers a tap.
    pub fn page(&mut self) {
        let mut c = sys::UiContent { next: self.0 };
        // SAFETY: c is a UiContent
        unsafe { sys::ui_content_page(&mut c) };
        self.0 = c.next;
    }
    /// `ui_content_step`: the next frame is a step of a movement.
    pub fn step(&mut self) {
        let mut c = sys::UiContent { next: self.0 };
        // SAFETY: as above
        unsafe { sys::ui_content_step(&mut c) };
        self.0 = c.next;
    }
    /// `ui_content_end`: the movement ended: its result is no step.
    pub fn end(&mut self) {
        let mut c = sys::UiContent { next: self.0 };
        // SAFETY: as above
        unsafe { sys::ui_content_end(&mut c) };
        self.0 = c.next;
    }
    /// `ui_content_frame`: a frame is made now (`sent`: it changes the picture and goes out);
    /// what it is. Forgets it, so the frames after it say nothing until told again.
    pub fn frame(&mut self, sent: bool) -> Frame {
        let mut c = sys::UiContent { next: self.0 };
        // SAFETY: as above
        let r = unsafe { sys::ui_content_frame(&mut c, sent as i32) };
        self.0 = c.next;
        match r { sys::UI_CONTENT_PAGE => Frame::Page, sys::UI_CONTENT_MOTION => Frame::Motion, _ => Frame::None }
    }
}
