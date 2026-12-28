//! `FrmHelp`, the System's Tips dialog, which a form's or an alert's
//! "i" opens.

use super::super::{Answer, Engine, Stop, fault};
use super::{BUTTON, CONTROL, CONTROL_STYLE, ENABLED, FIELD, REPEATING_BUTTON, USABLE};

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
    /// A tap on a dialog's title's "i", its Tips opened and closed: whether
    /// it was one: ten columns from twelve left of the window's right, as a
    /// form's, but eleven rows deep, a row more; beside it nothing
    /// [measured: case:keyboardhelp; case:keyboardhelpedge#below10,
    /// #below11, #right2, #right1, #left].
    pub(super) fn dialog_help(&mut self, form: u32, (x, y): (i32, i32)) -> Result<bool, Stop> {
        let help = self.read16(form + super::HELP)?;
        let ([_, _, width, _], _) = self.window_rectangles(form)?;
        if help == 0 || !(width - 12..width - 2).contains(&x) || !(0..11).contains(&y) {
            return Ok(false);
        }
        self.help(help)?;
        if self.stop_queued() {
            return fault("Applications tapped in the Tips of a system dialog: not measured");
        }
        Ok(true)
    }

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
    /// again; its arrows page as the button does. The scroll button's upper
    /// half, a tap on nothing, and a page the two ways would scroll apart
    /// are not measured.
    pub(in super::super) fn help(&mut self, id: u16) -> Answer {
        let Some(text) = self.any_resource(*b"tSTR", id) else {
            return fault(format!("FrmHelp of string {id}, which is not had"));
        };
        let text: Vec<u8> = text.iter().take_while(|&&b| b != 0).copied().collect();
        let (insertion, active, draw, window) =
            (self.inspt.enabled, self.forms.active, self.draw, self.events.active);
        self.insertion_enable(false)?;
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
        self.set_active_form(form)?;
        self.draw_form(form)?;
        // Its arrows set after it is drawn: with nothing to scroll, hidden,
        // their places erased [measured: case:formhelp#tips, the frame's
        // corner under the lower arrow white].
        self.help_scrollers(form, field, (up, down))?;
        loop {
            self.pictures_later()?;
            if let Some(key) = self.button_next() {
                if key != PAGE_DOWN {
                    return fault(format!("the Tips given key {key:#x}: not measured"));
                }
                self.help_page(form, field, (up, down), true)?;
                continue;
            }
            // A character written does nothing [measured:
            // case:timetips#written]; the linefeed's not measured.
            if self.writing_later(true)? {
                if self.keys_queued().iter().any(|&[key, _, _]| key < 0x20) {
                    return fault("the Tips given a control character: not measured");
                }
                continue;
            }
            let (x, y) = self.tap_later()?;
            let ([left, top, _, _], _) = self.window_rectangles(form)?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            let (ux, uy) = self.track_pen();
            // An arrow, enabled: a page its way, as the scroll button's;
            // held, it repeats, which pages no further where a page took
            // it to the end [measured: case:formhelp#arrow down, #arrow
            // up, #held down]. Held where it could go on is not measured.
            if let Some((index, enabled)) = self.help_arrow_at(form, (up, down), point)? {
                if !enabled {
                    continue;
                }
                let way_down = index == down;
                self.help_page(form, field, (up, down), way_down)?;
                let (top, visible, total) = self.field_lines(field)?;
                let more = if way_down { top + visible < total } else { top > 0 };
                if more && self.held_ticks() > super::REPEAT_FIRST {
                    return fault("the Tips' arrow held where it pages on: not measured");
                }
                continue;
            }
            // Its text, a field's: tapped or dragged over, a selection made
            // as in any field [measured: case:tipstaps#text, #dragged, from
            // the pen's point to its line's end]. Its title and the space
            // by its Done do nothing [measured: case:tipstaps#title,
            // #blank].
            let [fx, fy, fw, fh] = self.rect_at(field + 2)?;
            if (fx..fx + fw).contains(&point.0) && (fy..fy + fh).contains(&point.1) {
                self.field_dragged(field, point, (i32::from(ux) - left, i32::from(uy) - top))?;
                continue;
            }
            // Applications, or the Calculator's button, as in any dialog:
            // the Tips closed, and the program asked to stop, the dialog
            // under them left too [measured: case:helpevent#after,
            // case:tipsleft].
            let leaves = self.button_leaves(x, y);
            if leaves.is_some() {
                self.take_pen_up();
            }
            if leaves == Some(true) {
                self.enqueue_app_stop()?;
                break;
            }
            if self.dialog_control_at(form, point)? == Some(done) {
                break;
            }
        }
        self.erase_form(form)?;
        self.delete_form(form)?;
        if active != 0 {
            self.set_active_form(active)?;
        }
        self.draw = draw;
        self.set_active_window(window);
        self.insertion_enable(insertion)?;
        self.events_taken_by_dialog();
        Ok(())
    }

    /// The Tips paged a way: `FldScrollField` of the lines it shows less
    /// one, or of them all, which must come to the same, and its arrows
    /// set again and drawn.
    fn help_page(&mut self, form: u32, field: u32, (up, down): (u16, u16), way_down: bool) -> Answer {
        let (top, visible, total) = self.field_lines(field)?;
        let ends = |lines: usize| {
            if way_down {
                (top + lines).min(total.saturating_sub(visible))
            } else {
                top.saturating_sub(lines)
            }
        };
        if ends(visible - 1) != ends(visible) {
            return fault("the Tips paged where a page is not told apart: not measured");
        }
        self.scroll_field(field, (visible - 1) as u16, way_down)?;
        self.help_scrollers(form, field, (up, down))?;
        for index in [up, down] {
            let (_, at) = self.object(form, index)?;
            if self.control_attr(at)? & USABLE != 0 {
                self.redraw_control(at, true)?;
            }
        }
        Ok(())
    }

    /// The Tips' arrow under a point of its window, shown, and whether it
    /// is enabled; one disabled, gray, is taken and does nothing [measured:
    /// case:formhelp#arrow down 2, the lower one at the end]; one hidden is
    /// not there, and a tap on its place does nothing [measured:
    /// case:formhelp#hidden arrows, a short tip's].
    pub(super) fn help_arrow_at(&mut self, form: u32, (up, down): (u16, u16), (x, y): (i32, i32)) -> Result<Option<(u16, bool)>, Stop> {
        for index in [up, down] {
            let (_, at) = self.object(form, index)?;
            let [left, top, width, height] = self.rect_at(at + 2)?;
            if (left..left + width).contains(&x) && (top..top + height).contains(&y) {
                let attr = self.control_attr(at)?;
                if attr & USABLE == 0 {
                    continue;
                }
                return Ok(Some((index, attr & ENABLED != 0)));
            }
        }
        Ok(None)
    }

    /// The Tips' arrows as `FrmUpdateScrollers` sets them, of where its
    /// field can scroll.
    fn help_scrollers(&mut self, form: u32, field: u32, (up, down): (u16, u16)) -> Answer {
        let (top, visible, total) = self.field_lines(field)?;
        self.update_scrollers(form, (up, down), (top > 0, top + visible < total))
    }
}
