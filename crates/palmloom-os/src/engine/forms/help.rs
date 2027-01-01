//! `FrmHelp`, the System's Tips dialog, which a form's or an alert's
//! "i" opens.

use super::super::{Answer, Engine, Stop, fault};
use super::{Acted, BUTTON, CONTROL, CONTROL_STYLE, ENABLED, FIELD, REPEATING_BUTTON, USABLE};

/// The System's Tips form.
const FORM: u16 = 10400;

/// The scroll button's halves, the keys they give.
const PAGE_UP: u16 = 0x000B;
const PAGE_DOWN: u16 = 0x000C;

/// The Tips opened, past their drawing: their form made, the string found
/// and, by its length, laid out in their field, and their arrows set; and
/// closed, past what was behind them put back: their button let go of and
/// its sound, and the form deleted [measured: case:trapcost42, traced: of
/// 6, 121 and 460 characters 8.6, 13.3 and 19.6 ticks to the first event
/// waited for, and 3.7 from the pen's going up].
const OPENED_CLOCKS: u64 = 245_000;
const OPENED_CHARACTER_CLOCKS: u64 = 330;
const CLOSED_CLOCKS: u64 = 60_000;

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
        self.events_taken_by_dialog();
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
    /// button's halves page it [measured: case:formhelp#scrolled,
    /// case:tipspages]; Done ends it, all put back as it was, the form and
    /// window active before active again; its arrows page as the button
    /// does.
    pub(in super::super) fn help(&mut self, id: u16) -> Answer {
        // A string not had, as Rally's 1000 is not: the dialog, and nothing
        // in it [measured: case:corpus/rallytaps].
        let text = self.any_resource(*b"tSTR", id);
        let (insertion, active, draw, window) =
            (self.inspt.enabled, self.forms.active, self.draw, self.events.active);
        self.insertion_enable(false)?;
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        let (field, done, (up, down)) = self.help_parts(form)?;
        // Its own loop takes the window events made so far, and its own
        // [measured: case:formhelp, after the alert only its closing's].
        self.events_taken_by_dialog();
        // The resource itself, and no copy of it in the dynamic heap
        // [measured: the heap beside the reference's, KidsPilo's tips up].
        if let Some(text) = &text {
            let handle = self.resource_handle((*b"tSTR", id, 0), text)?;
            self.set_field_text_at(field, handle, 0, text.len() as u16)?;
        }
        self.set_active_form(form)?;
        // Drawn in the time a dialog takes, and what is done about that:
        // a tap made meanwhile is answered when it is over [measured:
        // case:trapcost42].
        let characters = text.as_ref().map_or(0, |text| text.len() as u64);
        self.cpu.cycles += OPENED_CLOCKS + OPENED_CHARACTER_CLOCKS * characters + self.form_clocks(form)? as u64;
        self.draw_form(form)?;
        // Its arrows set after it is drawn: with nothing to scroll, hidden,
        // their places erased [measured: case:formhelp#tips, the frame's
        // corner under the lower arrow white].
        self.help_scrollers(form, field, (up, down))?;
        'shown: loop {
            // At once too, a dialog before it left so [measured:
            // case:corpus/duelback].
            if self.dialog_left_over()? {
                break;
            }
            // Keys typed, dropped [measured: case:dialogkeys].
            if self.keys_typed()? {
                self.keys_queued();
                continue;
            }
            self.pictures_later()?;
            if let Some((key, times)) = self.button_keys_next() {
                // As it goes down, and again as it is let go [measured:
                // case:tipspages#button down, #button up].
                for _ in 0..times {
                    match key {
                        PAGE_UP | PAGE_DOWN => self.help_page(form, field, (up, down), key == PAGE_DOWN)?,
                        // Date Book's button: the Tips closed, the key
                        // going on [measured: case:helpbutton#tips].
                        _ => {
                            if self.button_ends(key)? {
                                break 'shown;
                            }
                        }
                    }
                }
                continue;
            }
            // A character written does nothing [measured:
            // case:timetips#written], a linefeed or a backspace neither:
            // only the page keys page it [read out: +$3F4AA to +$3F4DA;
            // measured: case:tipspages#return, #backspace].
            if self.writing_later(true)? {
                self.keys_queued();
                continue;
            }
            let (x, y) = self.tap_later()?;
            let ([left, top, _, _], _) = self.window_rectangles(form)?;
            let point = (i32::from(x) - left, i32::from(y) - top);
            // In its window, as the window events of its leaving say
            // [measured: case:dialogsleft, case:dialogsleft2].
            self.set_last_point((point.0 as i16, point.1 as i16));
            // An arrow, enabled: a page its way, and held, one as the wait
            // for each repeat is over, till a page takes it to the end
            // [read out: +$3F45E to +$3F4A8; measured: case:formhelp#arrow
            // down, #arrow up, #held down, case:tipspages].
            if let Some((index, enabled)) = self.help_arrow_at(form, (up, down), point)? {
                if enabled {
                    let (_, arrow) = self.object(form, index)?;
                    self.repeat_held(form, arrow, Acted::AfterTheWait, |engine| {
                        engine.help_page(form, field, (up, down), index == down)
                    })?;
                } else {
                    self.track_pen();
                }
                continue;
            }
            let (ux, uy) = self.dialog_held(form, point)?;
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
                self.left_by_button(x, y)?;
                break;
            }
            if self.dialog_control_at(form, point)? == Some(done) {
                break;
            }
        }
        // The window events of its leaving are the program's to take, or
        // the dialog's it is over [measured: case:corpus/tinylifekeys, its
        // trace].
        self.events_taken_by_dialog();
        self.cpu.cycles += CLOSED_CLOCKS;
        self.erase_form(form)?;
        self.let_go_text(field)?;
        self.delete_form(form)?;
        if active == 0 {
            self.set_active_window(window);
        } else {
            self.set_active_form(active)?;
        }
        self.draw = draw;
        self.insertion_enable(insertion)?;
        Ok(())
    }

    /// The Tips' field, its button's ID and its two arrows' places.
    fn help_parts(&mut self, form: u32) -> Result<(u32, u16, (u16, u16)), Stop> {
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
        Ok((field, done, (up, down)))
    }

    /// The Tips paged a way: `FldScrollField` of the lines it shows less
    /// one, and its arrows set again [read out: +$3F306 to +$3F384;
    /// measured: case:tipspages].
    fn help_page(&mut self, form: u32, field: u32, (up, down): (u16, u16), way_down: bool) -> Answer {
        let (_, visible, _) = self.field_lines(field)?;
        self.scroll_field(field, (visible - 1) as u16, way_down)?;
        self.help_scrollers(form, field, (up, down))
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
        self.update_scrollers(form, (up, down), (u8::from(top > 0), u8::from(top + visible < total)))
    }
}
