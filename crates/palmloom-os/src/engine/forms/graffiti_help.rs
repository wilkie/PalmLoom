//! `SysGraffitiReferenceDialog`, the System's Graffiti Help: Graffiti's
//! strokes, a picture a page.

use super::super::events::Waiting;
use super::super::{Answer, Engine, TICK, fault};
use super::Acted;

/// The System's form, its Done, its two arrows and the first of its pages'
/// pictures, and the last page [read out: +$50704, +$507CA].
const FORM: u16 = 11200;
const DONE: u16 = 11202;
const ARROWS: (u16, u16) = (11203, 11204);
const PAGES: u16 = 11205;
const LAST: u16 = 5;

/// The scroll button's halves, the keys they give.
const PAGE_UP: u16 = 0x000B;
const PAGE_DOWN: u16 = 0x000C;

/// Opened, from the call to its own loop, and a page turned, from the arrow
/// let go to its being shown (case:graffitihelp, traced: 11.7 ticks, and
/// from 3.6 to 3.9).
const OPENING: f64 = 11.7;
const TURNING: f64 = 3.7;

impl Engine {
    /// `void SysGraffitiReferenceDialog(ReferenceType referenceType)`.
    pub(in super::super) fn sys_graffiti_reference_dialog(&mut self) -> Answer {
        let page = self.byte(self.cpu.registers.sp())?;
        self.graffiti_help(page)
    }

    /// Graffiti's strokes: a page asked for, or, of 0xFF, the punctuation's
    /// under the punctuation shift, the extended shift's under that, and
    /// else the first; waited on, its arrows and the scroll button turning
    /// it a page, till Done [read out: +$507CA; measured:
    /// case:graffitihelp, case:graffitihelpcalls; the pages the two shifts
    /// open it at read out only].
    pub(in super::super) fn graffiti_help(&mut self, page: u8) -> Answer {
        let mut page = match page {
            0xFF if self.events.graffiti.punctuation.is_some() => 2,
            0xFF if self.events.graffiti.waiting == Waiting::Extended => 4,
            0xFF => 0,
            page if u16::from(page) <= LAST => u16::from(page),
            page => return fault(format!("Graffiti Help's page {page}, which it has not: not measured")),
        };
        let (insertion, active, draw, window) =
            (self.inspt.enabled, self.forms.active, self.draw, self.events.active);
        self.insertion_enable(false)?;
        let opened = self.cpu.cycles;
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        let arrows = (self.object_index(form, ARROWS.0)?, self.object_index(form, ARROWS.1)?);
        let picture = self.object_index(form, PAGES + page)?;
        self.set_object_usable(form, picture, true)?;
        self.update_scrollers(form, arrows, (u8::from(page > 0), u8::from(page < LAST)))?;
        self.events_taken_by_dialog();
        self.set_active_form(form)?;
        self.draw_form(form)?;
        self.cpu.cycles = self.cpu.cycles.max(opened + (OPENING * TICK) as u64);
        'shown: loop {
            if self.dialog_left_over()? {
                break;
            }
            // Keys typed, dropped [measured: case:dialogkeys].
            if self.keys_typed()? {
                self.keys_queued();
                continue;
            }
            self.pictures_later()?;
            if let Some(key) = self.button_next() {
                // Its key as it goes down, and again as it is let go
                // [measured: case:graffitihelp#page up, #page down, two
                // pages a press].
                for _ in 0..2 {
                    match key {
                        PAGE_UP => self.graffiti_page(form, arrows, &mut page, false)?,
                        PAGE_DOWN => self.graffiti_page(form, arrows, &mut page, true)?,
                        // [measured: case:helpbutton#graffiti].
                        _ => {
                            if self.button_ends(key)? {
                                break 'shown;
                            }
                        }
                    }
                }
                continue;
            }
            // A character written, for no field, does nothing [measured:
            // case:graffitihelpcalls#written], nor do an arrow or a
            // backspace: only the page keys turn it [read out: +$508A6 to
            // +$5095E; measured: case:helpcontrol].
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
            // An arrow held pages on, each page as the wait for the next
            // repeat is over [measured: case:graffitihelphold].
            if let Some((index, true)) = self.help_arrow_at(form, arrows, point)? {
                let (_, arrow) = self.object(form, index)?;
                self.repeat_held(form, arrow, Acted::AfterTheWait, |engine| {
                    engine.graffiti_page(form, arrows, &mut page, index == arrows.1)
                })?;
                continue;
            }
            self.dialog_held(form, point)?;
            let leaves = self.button_leaves(x, y);
            if leaves.is_some() {
                self.take_pen_up();
            }
            if leaves == Some(true) {
                self.left_by_button(x, y)?;
                break;
            }
            if self.dialog_control_at(form, point)? == Some(DONE) {
                break;
            }
        }
        // The window events of its leaving are the program's to take
        // [measured: case:graffitihelpcalls, a `winExitEvent` and a
        // `winEnterEvent`].
        self.events_taken_by_dialog();
        self.erase_form(form)?;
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

    /// The page before or the one after shown in this one's place, and the
    /// arrows set; nothing past either end [read out: +$50704].
    fn graffiti_page(&mut self, form: u32, arrows: (u16, u16), page: &mut u16, way_down: bool) -> Answer {
        let to = if way_down { *page + 1 } else { page.wrapping_sub(1) };
        if to > LAST {
            return Ok(());
        }
        let began = self.cpu.cycles;
        let (from, picture) = (self.object_index(form, PAGES + *page)?, self.object_index(form, PAGES + to)?);
        self.set_object_usable(form, from, false)?;
        self.set_object_usable(form, picture, true)?;
        self.update_scrollers(form, arrows, (u8::from(to > 0), u8::from(to < LAST)))?;
        *page = to;
        self.cpu.cycles = self.cpu.cycles.max(began + (TURNING * TICK) as u64);
        Ok(())
    }
}
