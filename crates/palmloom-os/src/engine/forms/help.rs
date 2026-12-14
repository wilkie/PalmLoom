//! `FrmHelp`, the System's Tips dialog, which a form's or an alert's
//! "i" opens.

use super::super::{Answer, Engine, fault};
use super::{BUTTON, CONTROL, CONTROL_STYLE, FIELD, REPEATING_BUTTON, USABLE};

/// The System's Tips form.
const FORM: u16 = 10400;

/// The scroll button's lower half, the key it gives.
const PAGE_DOWN: u16 = 0x000C;

/// Where a title's "i" is taken, in its window: the round place it is
/// drawn on [measured: case:formhelp, a tap on its middle].
pub(in super::super) fn on_help(width: i32, (x, y): (i32, i32)) -> bool {
    (width - 12..width - 2).contains(&x) && (0..10).contains(&y)
}

impl Engine {
    /// `void FrmHelp(UInt16 helpMsgId)`.
    pub(in super::super) fn frm_help(&mut self) -> Answer {
        let id = self.arg16(0)?;
        self.help(id)
    }

    /// The Tips dialog [measured: case:formhelp, its trace: `FrmHelp`,
    /// the insertion point put off, `FrmInitForm` of the System's form
    /// 10400, `FldSetTextHandle` of the string, `FrmSetActiveForm`,
    /// `FrmDrawForm`, then `FrmUpdateScrollers`, then its own loop]: the
    /// string, the program's or the System's, in its field, its arrows
    /// where it scrolls; drawn over what is shown, waited on; the scroll
    /// button's lower half a page down, `FldScrollField` of the lines it
    /// shows less one or of them all, which come to the same there
    /// [measured: case:formhelp#scrolled, to the last page]; Done ends it,
    /// all put back as it was, the form and window active before active
    /// again. Its arrows tapped, the scroll button's upper half, a tap on
    /// nothing, and a page down the two ways would scroll apart are not
    /// measured.
    pub(in super::super) fn help(&mut self, id: u16) -> Answer {
        let Some(text) = self.any_resource(*b"tSTR", id) else {
            return fault(format!("FrmHelp of string {id}, which is not had"));
        };
        let text: Vec<u8> = text.iter().take_while(|&&b| b != 0).copied().collect();
        let (insertion, active, draw, window) =
            (self.fields_insertion_enabled(), self.forms.active, self.draw, self.events.active);
        self.set_insertion_enabled(false);
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        let (mut field, mut done, mut arrows) = (None, None, Vec::new());
        for index in 0..self.object_count(form)? {
            match self.object(form, index)? {
                (FIELD, at) => field = Some(at),
                (CONTROL, at) => match self.byte(at + CONTROL_STYLE)? {
                    BUTTON => done = Some(self.read16(at)?),
                    REPEATING_BUTTON => arrows.push(index),
                    _ => {}
                },
                _ => {}
            }
        }
        let (Some(field), Some(done), &[up, down]) = (field, done, arrows.as_slice()) else {
            return fault("the Tips form not a field, a button and two arrows");
        };
        // Its own loop takes the window events made so far, and its own
        // [measured: case:formhelp, after the alert only its closing's].
        self.events_taken_by_dialog();
        self.set_field_text(field, &text, false)?;
        self.set_active_form(form);
        self.draw_form(form)?;
        // Its arrows set after it is drawn: with nothing to scroll, hidden,
        // their places erased [measured: case:formhelp#tips, the frame's
        // corner under the lower arrow white].
        self.help_scrollers(form, field, (up, down))?;
        loop {
            self.pictures_later()?;
            if let Some(key) = self.button_next() {
                let (top, visible, total) = self.field_lines(field)?;
                let last_page = total.saturating_sub(visible);
                match key {
                    PAGE_DOWN if (top + visible - 1).min(last_page) == (top + visible).min(last_page) => {
                        self.scroll_field(field, (visible - 1) as u16, true)?;
                        self.help_scrollers(form, field, (up, down))?;
                        for index in [up, down] {
                            let (_, at) = self.object(form, index)?;
                            if self.control_attr(at)? & USABLE != 0 {
                                self.redraw_control(at, true)?;
                            }
                        }
                    }
                    PAGE_DOWN => return fault("the Tips paged down where a page is not told apart: not measured"),
                    _ => return fault(format!("the Tips given key {key:#x}: not measured")),
                }
                continue;
            }
            let (x, y) = self.tap_later()?;
            let ([left, top, _, _], _) = self.window_rectangles(form)?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            self.track_pen();
            match self.dialog_control_at(form, point)? {
                Some(button) if button == done => break,
                _ => return fault("the Tips tapped elsewhere than its Done: not measured"),
            }
        }
        self.erase_form(form)?;
        self.delete_form(form)?;
        if active != 0 {
            self.set_active_form(active);
        }
        self.draw = draw;
        self.set_active_window(window);
        self.set_insertion_enabled(insertion);
        self.events_taken_by_dialog();
        Ok(())
    }

    /// The Tips' arrows as `FrmUpdateScrollers` sets them, of where its
    /// field can scroll.
    fn help_scrollers(&mut self, form: u32, field: u32, (up, down): (u16, u16)) -> Answer {
        let (top, visible, total) = self.field_lines(field)?;
        self.update_scrollers(form, (up, down), (top > 0, top + visible < total))
    }
}
