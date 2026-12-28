//! `SelectTimeV33`, the System's dialog for an event's start and end.

use super::super::font::Ink;
use super::super::prefs::TIME_FORMAT;
use super::super::time::time_text;
use super::super::window::Mode;
use super::super::{Answer, Engine, Stop, fault};
use super::{CONTROL, CONTROL_TEXT, LIST, Next, ON, SIMPLE_FRAME, TITLE, USABLE};

/// The System's form, its start and end push buttons, its lists, and its
/// buttons [measured: case:datetime, its trace].
const FORM: u16 = 10200;
const START: u16 = 10204;
const END: u16 = 10205;
const HOURS: u16 = 10206;
const MINUTES: u16 = 10207;
const OK: u16 = 10208;
const CANCEL: u16 = 10209;
const NO_TIME: u16 = 10210;
/// How far an arrow moves the hours: a page less a row [measured:
/// case:datetime, from 8 down to noon, the last, and up to 1].
const PAGE_LESS: i32 = 1;

/// The lists' font, bold, and each list's numbers' right edge in from its
/// left; the minutes' marks, three square, beside :00 and :30
/// [measured: case:datetime#settime].
const BOLD: u8 = 1;
const HOURS_RIGHT: i32 = 14;
const MINUTES_RIGHT: i32 = 18;
const MARK: [i32; 3] = [2, 4, 3];
/// The hours' arrows, the symbol font's characters 8 and 7, ten in from
/// the list's right and a row down in its first and last rows
/// [measured: case:datetime#settime].
const SYMBOL: u8 = 3;
const ARROWS: [u8; 2] = [8, 7];
const ARROW_IN: i32 = 10;

/// The time formats measured: the reset's, 12 hours with am and pm, and
/// 24 hours, HH:MM [measured: case:datetime, case:prefhours].
const TIME_FORMATS: [u8; 2] = [TIME_FORMAT, 2];

/// What the dialog keeps: the start and end, in minutes from midnight,
/// whether there is no time, which of start or end the lists show, and
/// the hours' list's first row.
struct Times {
    start: i32,
    end: i32,
    untimed: bool,
    editing_end: bool,
    top: i32,
}

/// Keys given to the dialog, which drops them, a letter, the period and
/// the page keys [measured: case:pickerkeys]; but backspace, no time, the
/// linefeed, OK, the next field's character, the other of start and end,
/// and a digit, typed into the time [read out: +$4A15A, +$49AA8], which
/// are not measured.
fn time_keys_dropped(keys: &[[u16; 3]]) -> Answer {
    for &[key, _, _] in keys {
        if [0x08, 0x0A, 0x0103].contains(&key) || (0x30..=0x39).contains(&key) {
            return fault(format!("SelectTimeV33 given the key {key:#x}: not measured"));
        }
    }
    Ok(())
}

impl Engine {
    /// `Boolean SelectTimeV33(TimeType *startTimeP, TimeType *endTimeP,
    /// Boolean untimed, const Char *titleP, Int16 startOfDay)`: the
    /// System's form 10200 done as a dialog, its title the one given; the
    /// hours' list from the start of day. OK answers true and the times,
    /// or none; Cancel false, the times as they were [measured:
    /// case:datetime].
    pub(in super::super) fn select_time(&mut self) -> Answer {
        let (start_at, end_at) = (self.arg32(0)?, self.arg32(4)?);
        let untimed = self.byte(self.cpu.registers.sp() + 8)? != 0;
        let title = self.arg32(10)?;
        let start_of_day = i32::from(self.arg16(14)? as i16);
        // The time format the reset leaves, 12 hours, or 24 hours as
        // `PrefSetPreference` may make it: another is not measured.
        if !TIME_FORMATS.contains(&self.time_format()) {
            return fault("SelectTimeV33 in a time format not measured");
        }
        let minutes_at = |engine: &Self, at: u32| -> Result<i32, Stop> {
            Ok(i32::from(engine.byte(at)?) * 60 + i32::from(engine.byte(at + 1)?))
        };
        let mut times = Times {
            start: minutes_at(self, start_at)?,
            end: minutes_at(self, end_at)?,
            untimed,
            editing_end: false,
            top: start_of_day,
        };
        if !(0..24).contains(&start_of_day) || times.end < times.start {
            return fault("SelectTimeV33 of times not measured");
        }
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        for index in 0..self.object_count(form)? {
            match self.object(form, index)? {
                (TITLE, at) => self.write32(at + 8, title)?,
                // The lists drawn here, not as lists.
                (LIST, at) => {
                    let attr = self.read16(at + 10)?;
                    self.write16(at + 10, attr & !USABLE)?;
                }
                _ => {}
            }
        }
        // Of a time, the start's push button on [measured:
        // case:pickerkeys#time drawn].
        if !untimed {
            let start = self.time_control(form, START)?;
            self.set_control_attr(start, ON, true)?;
        }
        self.time_labels(form, &times, false)?;
        let answer = self.select_time_dialog(form, &mut times)?;
        self.delete_form(form)?;
        // No time, `noTime` for both: the Date Book makes its event
        // untimed [measured: case:datenotime#ok].
        if answer && times.untimed {
            self.write(start_at, &[0xFF, 0xFF])?;
            self.write(end_at, &[0xFF, 0xFF])?;
        } else if answer {
            for (at, time) in [(start_at, times.start), (end_at, times.end)] {
                self.write(at, &[(time / 60) as u8, (time % 60) as u8])?;
            }
        }
        self.cpu.registers.d[0] = u32::from(answer);
        Ok(())
    }

    /// The control of the form with this id.
    fn time_control(&self, form: u32, id: u16) -> Result<u32, Stop> {
        for index in 0..self.object_count(form)? {
            let (kind, at) = self.object(form, index)?;
            if (kind == CONTROL || kind == LIST) && self.read16(at)? == id {
                return Ok(at);
            }
        }
        fault(format!("SelectTimeV33's form without {id}"))
    }

    /// The start and end push buttons' labels: the times, or nothing with
    /// no time; drawn again if the form is.
    fn time_labels(&mut self, form: u32, times: &Times, drawn: bool) -> Answer {
        for (id, time) in [(START, times.start), (END, times.end)] {
            let control = self.time_control(form, id)?;
            let text = if times.untimed {
                String::new()
            } else {
                time_text((time / 60) as u8, (time % 60) as u8, self.time_format()).unwrap_or_default()
            };
            let to = self.read32(control + CONTROL_TEXT)?;
            self.write(to, text.as_bytes())?;
            self.write(to + text.len() as u32, &[0])?;
            if drawn {
                self.redraw_control(control, true)?;
            }
        }
        Ok(())
    }

    /// The dialog drawn and the pen followed: whether OK was tapped.
    fn select_time_dialog(&mut self, form: u32, times: &mut Times) -> Result<bool, Stop> {
        let was = self.forms.active;
        self.dispose_menu()?;
        self.set_active_form(form)?;
        self.draw_form(form)?;
        self.draw_time_lists(form, times)?;
        self.events_taken_by_dialog();
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let (answer, point) = loop {
            let (x, y) = match self.dialog_next()? {
                Next::Tap(x, y) => (x, y),
                Next::Keys(keys) if self.picker_left(&keys)? => break (false, (0, 0)),
                Next::Keys(keys) => {
                    time_keys_dropped(&keys)?;
                    continue;
                }
            };
            let point = (i32::from(x) - left, i32::from(y) - top);
            self.track_pen();
            if let Some(leaves) = self.button_leaves(x, y) {
                self.take_pen_up();
                if leaves {
                    self.enqueue_app_stop()?;
                    break (false, point);
                }
                continue;
            }
            if let Some(answer) = self.select_time_tap(form, times, point)? {
                break (answer, point);
            }
        };
        self.set_last_point((point.0 as i16, point.1 as i16));
        self.erase_form(form)?;
        if was != 0 {
            self.set_active_form(was)?;
        }
        Ok(answer)
    }

    /// A tap in the dialog: whether it is done, and if so whether OK.
    fn select_time_tap(
        &mut self,
        form: u32,
        times: &mut Times,
        (x, y): (i32, i32),
    ) -> Result<Option<bool>, Stop> {
        let inside = |[l, t, w, h]: [i32; 4]| (l..l + w).contains(&x) && (t..t + h).contains(&y);
        let line = Self::measured(BOLD, b"")?.1;
        for list in [HOURS, MINUTES] {
            let at = self.time_control(form, list)?;
            let bounds @ [_, top, _, _] = self.rect_at(at + 2)?;
            if !inside(bounds) {
                continue;
            }
            let row = (y - top) / line;
            // The hours' arrows, in the first and last rows' right: a page
            // up or down, the hours shown again. Where there is no arrow
            // there, nothing: the last row's, the list at its end
            // [measured: case:datetime#down2].
            let [left, _, width, height] = bounds;
            let rows = height / line;
            if list == HOURS && x >= left + width - ARROW_IN {
                let page = rows - PAGE_LESS;
                let moved = if row == 0 && times.top > 0 {
                    Some((times.top - page).max(0))
                } else if row == rows - 1 && times.top + rows < 24 {
                    Some((times.top + page).min(24 - rows))
                } else {
                    None
                };
                if let Some(top) = moved {
                    times.top = top;
                    self.draw_time_lists(form, times)?;
                    return Ok(None);
                }
                // So the first row's, the list at its top [measured:
                // case:datetimelate#up3].
                if row == 0 || row == rows - 1 {
                    return Ok(None);
                }
            }
            // An hour or a minute: the time the lists show set to it, the
            // end as far after the start as it was [measured:
            // case:datetime#hour, #minute].
            if times.editing_end {
                // The end's hour or minute set, the start left [measured:
                // case:datetime#endhour, case:datetime#endminute]. An end
                // before the start is the start, minutes and all
                // [measured: case:datetimeup#early, 7 for an end of 9:00
                // after a start of 8:00; case:datetimeup24#earlier, 7 for
                // an end of 8:45, which becomes 8:00].
                let (hour, minute) = (times.end / 60, times.end % 60);
                let mut end = if list == HOURS {
                    (times.top + row) % 24 * 60 + minute
                } else {
                    hour * 60 + row * 5
                };
                if end < times.start {
                    end = times.start;
                }
                times.end = end;
                self.time_labels(form, times, true)?;
                self.draw_time_lists(form, times)?;
                return Ok(None);
            }
            let length = times.end - times.start;
            let (hour, minute) = (times.start / 60, times.start % 60);
            times.start = if list == HOURS {
                (times.top + row) % 24 * 60 + minute
            } else {
                hour * 60 + row * 5
            };
            // An end past midnight the day's last, 11:55 pm [measured:
            // case:datetimelate#eleven, a start of 11:00 pm an hour long].
            times.end = (times.start + length).min(24 * 60 - 5);
            times.untimed = false;
            self.time_labels(form, times, true)?;
            self.draw_time_lists(form, times)?;
            return Ok(None);
        }
        for (_, at) in self.controls(form)? {
            let id = self.read16(at)?;
            if self.control_attr(at)? & USABLE == 0 || !inside(self.rect_at(at + 2)?) {
                continue;
            }
            return match id {
                OK => Ok(Some(true)),
                CANCEL => Ok(Some(false)),
                // A push button: on, the other off, and the lists showing
                // its time; with no time, the times as they were given
                // [measured: case:datetime#end, the end tapped with no time].
                START | END => {
                    times.editing_end = id == END;
                    let had_none = times.untimed;
                    times.untimed = false;
                    for (button, on) in [(START, id == START), (END, id == END)] {
                        let control = self.time_control(form, button)?;
                        if self.control_attr(control)? & ON != 0 && !on {
                            self.set_control_attr(control, ON, false)?;
                            self.redraw_control(control, true)?;
                        }
                    }
                    if had_none {
                        self.time_labels(form, times, true)?;
                    }
                    self.set_control_attr(at, ON, true)?;
                    self.redraw_control(at, true)?;
                    self.draw_time_lists(form, times)?;
                    Ok(None)
                }
                // No Time: the times' labels emptied, neither push button
                // on, and nothing chosen in the lists, which stay where
                // they were; with none already, nothing [measured:
                // case:datetime#notime; case:datenotime#notime, of a time].
                NO_TIME => self.no_time(form, times).map(|()| None),
                _ => fault(format!("SelectTimeV33: control {id} tapped: not measured")),
            };
        }
        // On none of its controls: nothing [measured:
        // case:datetimelate#nothing, below the end's label].
        Ok(None)
    }

    /// No Time tapped with a time: none, neither push button on.
    fn no_time(&mut self, form: u32, times: &mut Times) -> Answer {
        if times.untimed {
            return Ok(());
        }
        times.untimed = true;
        for button in [START, END] {
            let control = self.time_control(form, button)?;
            if self.control_attr(control)? & ON != 0 {
                self.set_control_attr(control, ON, false)?;
            }
        }
        self.time_labels(form, times, true)?;
        self.draw_time_lists(form, times)
    }

    /// The hours' and minutes' lists drawn: framed, each number bold and
    /// right-aligned, the hours twelve to a page from the first row kept,
    /// with arrows where there are more; the time shown inverted, none
    /// with no time [measured: case:datetime].
    fn draw_time_lists(&mut self, form: u32, times: &Times) -> Answer {
        let was = self.draw;
        self.draw = form;
        let drawn = self.draw_time_lists_in(form, times);
        self.draw = was;
        drawn
    }

    fn draw_time_lists_in(&mut self, form: u32, times: &Times) -> Answer {
        let line = Self::measured(BOLD, b"")?.1;
        let shown = if times.editing_end { times.end } else { times.start };
        let twelve_hours = self.time_format() == TIME_FORMAT;
        for list in [HOURS, MINUTES] {
            let at = self.time_control(form, list)?;
            let bounds @ [left, top, width, height] = self.rect_at(at + 2)?;
            self.frame_in_draw(SIMPLE_FRAME, bounds, Mode::Draw)?;
            self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
            let rows = height / line;
            for row in 0..rows {
                let y = top + row * line;
                // Noon is "12" with a P after it, the 12 placed as the other
                // hours are [measured: case:datetime#settime]; in 24 hours,
                // the hours as they are, no P [measured:
                // case:prefhours#settime]. Midnight is "12" with an A
                // after it [measured: case:datetimeup#up]; in 24 hours, "0"
                // [measured: case:datetimeup24#up].
                let (text, chosen, after) = if list == HOURS {
                    let hour = (times.top + row) % 24;
                    let twelve = if hour % 12 == 0 { 12 } else { hour % 12 };
                    let after = match hour {
                        0 if twelve_hours => "A",
                        12 if twelve_hours => "P",
                        _ => "",
                    };
                    let shown_hour = if twelve_hours { twelve } else { hour };
                    (shown_hour.to_string(), hour == shown / 60, after)
                } else {
                    (format!("{:02}", row * 5), row * 5 == shown % 60, "")
                };
                let (wide, _) = Self::measured(BOLD, text.as_bytes())?;
                let text = format!("{text}{after}");
                let right = if list == HOURS { HOURS_RIGHT } else { MINUTES_RIGHT };
                self.draw_text(BOLD, text.as_bytes(), (left + right - wide, y), Ink::Paint)?;
                if list == MINUTES && (row == 0 || row == 6) {
                    let [x, down, side] = MARK;
                    self.rectangle_in_draw([left + x, y + down, side, side], 0, Mode::Draw)?;
                }
                if chosen && !times.untimed {
                    self.rectangle_in_draw([left, y, width, line], 0, Mode::Invert)?;
                }
            }
            if list == HOURS {
                let more = [times.top > 0, times.top + rows < 24];
                for (index, (arrow, shown)) in ARROWS.into_iter().zip(more).enumerate() {
                    if !shown {
                        continue;
                    }
                    let y = 1 + if index == 0 { top } else { top + (rows - 1) * line };
                    self.draw_text(SYMBOL, &[arrow], (left + width - ARROW_IN, y), Ink::Invert)?;
                }
            }
        }
        Ok(())
    }
}
