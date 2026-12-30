//! `SelectTimeV33`, the System's dialog for an event's start and end.

use super::super::font::Ink;
use super::super::system::on_button;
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
/// The hours the list shows.
const SHOWN_HOURS: i32 = 12;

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
/// The side of the square an arrow takes taps in, in the list's corners.
const ARROW_SIDE: i32 = 9;

/// Whether the hours' list is of 24 in a time format, 2 or 5, or else of
/// twelve and A and P; and whether what is typed is read as of 24, in 7
/// too [read out: Palm III ROM 3.0 +$49D48, +$49ABA; measured:
/// case:datetime, case:prefhours, case:formats].
fn listed_of_24(format: u8) -> bool {
    matches!(format, 2 | 5)
}

fn typed_of_24(format: u8) -> bool {
    listed_of_24(format) || format == 7
}

/// The end as far after the start as it was, or before it; one past
/// midnight, or before the day, the day's last, 11:55 pm [read out: Palm
/// III ROM 3.0 +$49BAE; measured: case:datetimelate#eleven, a start of
/// 11:00 pm an hour long]. How long it was is kept as the dialog opens,
/// and as the end is set, not taken again from an end so cut short
/// [read out: +$49C18; measured: case:formats#an odd minute].
fn moved_end(start: i32, length: i32) -> i32 {
    let end = start + length;
    if (0..24 * 60).contains(&end) { end } else { 24 * 60 - 5 }
}

/// What the dialog keeps: the start, the end and how long between, in
/// minutes from midnight, whether there is no time, which of start or end
/// the lists show, and the hours' list's first row.
struct Times {
    start: i32,
    end: i32,
    length: i32,
    untimed: bool,
    editing_end: bool,
    /// Whether the start's and the end's labels are empty, and the hour's
    /// and the minutes' rows chosen in the lists, kept apart from the
    /// times [read out: +$49E10 to +$4A294; measured: case:timenextnone].
    unlabelled: [bool; 2],
    chosen: [Option<i32>; 2],
    top: i32,
    /// The first hour a day has, and what is typed of a time.
    from: i32,
    typed: Vec<u8>,
}

/// The keys that do something but type: backspace, no time; the linefeed,
/// OK; and the next field's, the other of start and end [read out:
/// +$4A15A, +$4A1C0, +$4A1CE; measured: case:timetyped].
const FIRST_HOUR: i32 = 8;
const NONE_KEY: u16 = 0x08;
const OK_KEY: u16 = 0x0A;
const NEXT_KEY: u16 = 0x0103;

/// A character typed after others as a time: the hour and minute they
/// make, where it can follow them, kept with them; none where it cannot.
/// Up to 12 (or to 24, in 24 hours) an hour, then its minutes, the last a
/// 0 or a 5; in 12 hours, an hour before `from` is an afternoon's, and a
/// and p after any make it morning or afternoon [read out: +$496A2,
/// +$49924; measured: case:timetyped].
fn time_typed(typed: &mut Vec<u8>, key: u8, twelve_hours: bool, from: i32) -> Option<(i32, i32)> {
    let digit = key.is_ascii_digit();
    let ends = matches!(key, b'0' | b'5');
    let first = typed.first().copied().unwrap_or(0);
    let second = typed.get(1).copied().unwrap_or(0);
    // Whether the first two are an hour, by what the format's hours are.
    let (tens, units) = if twelve_hours { (b'1', b'2') } else { (b'2', b'3') };
    let hour_of_two = first < tens || first == tens && second <= units;
    let half = twelve_hours && !typed.is_empty() && matches!(key, b'a' | b'A' | b'p' | b'P');
    // A morning or afternoon given, digits after are not taken.
    let closed = twelve_hours && typed.last().is_some_and(|last| !last.is_ascii_digit());
    let takes = half
        || digit
            && !closed
            && match typed.len() {
                0 => true,
                1 => first == b'0' || !twelve_hours && first == b'1' || key < b'6',
                2 => hour_of_two && key < b'6' || ends,
                3 => ends && hour_of_two,
                _ => false,
            };
    if !takes || half && closed {
        return None;
    }
    typed.push(key);
    let afternoon = |hour: i32| if twelve_hours && hour != 0 && hour < from { hour + 12 } else { hour };
    let (mut hour, mut minute) = (0, 0);
    for (index, &character) in typed.iter().take_while(|c| c.is_ascii_digit()).enumerate() {
        let value = i32::from(character - b'0');
        match index {
            0 => hour = afternoon(value),
            1 if hour == 0 => hour = afternoon(value),
            1 if twelve_hours && (hour == 1 || hour == 13) && value <= 2 => hour = afternoon(value + 10),
            1 if !twelve_hours && (hour < 2 || hour == 2 && value < 4) => hour = hour * 10 + value,
            1 => minute = value * 10,
            2 => {
                let whole = if twelve_hours { (10..13).contains(&hour) || hour > 21 } else { hour > 9 };
                minute = if whole || first == b'0' { value * 10 } else { minute + value };
            }
            _ => minute += value,
        }
    }
    match typed.last() {
        Some(b'a' | b'A') if hour > 12 => hour -= 12,
        Some(b'p' | b'P') if hour < 12 => hour += 12,
        _ => {}
    }
    Some((hour, minute))
}

/// A list's arrow's square, up or down, at the right of its first row or
/// its last.
fn arrow_square([left, top, width, height]: [i32; 4], up: bool) -> [i32; 4] {
    let y = if up { top } else { top + height - ARROW_SIDE };
    [left + width - ARROW_SIDE, y, ARROW_SIDE, ARROW_SIDE]
}

impl Times {
    /// The lists' rows chosen, those of the time being set, the hours'
    /// list with its hour in it, as `LstSetSelection` has it [read out:
    /// +$49F4A; measured: case:corpus/helddate].
    fn choose_shown(&mut self) {
        let time = if self.editing_end { self.end } else { self.start };
        self.chosen = [Some(time / 60), Some(time % 60 / 5)];
        self.show_hour(time / 60);
    }

    /// The hours' list with this hour in it: from it on, or to the last
    /// page.
    fn show_hour(&mut self, hour: i32) {
        if hour < self.top {
            self.top = hour;
        } else if hour >= self.top + SHOWN_HOURS {
            self.top = hour.min(24 - SHOWN_HOURS);
        }
    }
}

impl Engine {
    /// `Boolean SelectTimeV33(TimeType *startTimeP, TimeType *endTimeP,
    /// Boolean untimed, const Char *titleP, Int16 startOfDay)`: the
    /// System's form 10200 done as a dialog, its title the one given. OK answers true and the times,
    /// or none; Cancel false, the times as they were [measured:
    /// case:datetime].
    pub(in super::super) fn select_time(&mut self) -> Answer {
        let (start_at, end_at) = (self.arg32(0)?, self.arg32(4)?);
        let untimed = self.byte(self.cpu.registers.sp() + 8)? != 0;
        let title = self.arg32(10)?;
        let start_of_day = i32::from(self.arg16(14)? as i16);
        let minutes_at = |engine: &Self, at: u32| -> Result<i32, Stop> {
            Ok(i32::from(engine.byte(at)?) * 60 + i32::from(engine.byte(at + 1)?))
        };
        let (start, end) = (minutes_at(self, start_at)?, minutes_at(self, end_at)?);
        let mut times = Times {
            length: end - start,
            start,
            end,
            untimed,
            editing_end: false,
            unlabelled: [untimed; 2],
            chosen: [None; 2],
            top: FIRST_HOUR,
            from: start_of_day.min(12),
            typed: Vec::new(),
        };
        // The hours' list from eight, whatever the start of day, but the
        // start's hour in it [read out: +$49D7E; measured:
        // case:timequeued].
        times.show_hour(times.start / 60);
        if !untimed {
            times.choose_shown();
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
        for (id, time, empty) in [
            (START, times.start, times.unlabelled[0]),
            (END, times.end, times.unlabelled[1]),
        ] {
            let control = self.time_control(form, id)?;
            let text = if empty {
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
                Next::Left => break (false, (0, 0)),
                Next::Keys(keys) if self.picker_left(&keys)? => break (false, (0, 0)),
                Next::Keys(keys) => {
                    if self.time_keys(form, times, &keys)? {
                        break (true, (0, 0));
                    }
                    continue;
                }
            };
            let point = (i32::from(x) - left, i32::from(y) - top);
            self.select_time_held(form, times, point)?;
            if on_button(x, y) {
                self.take_pen_up();
                if self.button_leaves(x, y) == Some(true) {
                    self.left_by_button(x, y)?;
                    break (false, point);
                }
                continue;
            }
            // Its title's "i", its Tips [measured: case:timetips]; left by
            // the Applications button, it is left too [measured:
            // case:corpus/tipsleft2].
            if self.dialog_help(form, point)? {
                if self.stop_queued() {
                    break (false, (0, 0));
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

    /// Keys given to the dialog: whether one is OK's. Those that type no
    /// time do nothing, a letter, the period and the page keys among them
    /// [measured: case:pickerkeys, case:timetyped].
    fn time_keys(&mut self, form: u32, times: &mut Times, keys: &[[u16; 3]]) -> Result<bool, Stop> {
        for &[key, _, _] in keys {
            match key {
                OK_KEY => return Ok(true),
                NONE_KEY => {
                    times.typed.clear();
                    self.no_time(form, times)?;
                }
                // The other push button on, the lists left as they are,
                // showing the one before; with no time, the start's, the
                // times as they were before, the labels still empty
                // [measured: case:timenextnone, case:timenextok].
                NEXT_KEY => {
                    times.typed.clear();
                    times.editing_end = !times.untimed && !times.editing_end;
                    times.untimed = false;
                    self.time_button(form, times.editing_end)?;
                }
                _ => self.time_key(form, times, key)?,
            }
        }
        Ok(false)
    }

    /// The start's or the end's push button on, the other off.
    fn time_button(&mut self, form: u32, end: bool) -> Answer {
        for (button, on) in [(START, !end), (END, end)] {
            let control = self.time_control(form, button)?;
            self.set_control_value(control, on)?;
        }
        Ok(())
    }

    /// A character typed: the start or the end the time it makes with
    /// those before, the other moved as an hour chosen moves it.
    fn time_key(&mut self, form: u32, times: &mut Times, key: u16) -> Answer {
        let Ok(key) = u8::try_from(key) else {
            return Ok(());
        };
        let twelve_hours = !typed_of_24(self.time_format());
        let from = if times.editing_end { times.start / 60 } else { times.from };
        let Some((hour, minute)) = time_typed(&mut times.typed, key, twelve_hours, from) else {
            return Ok(());
        };
        let time = hour * 60 + minute;
        if times.editing_end {
            times.end = time.max(times.start);
            times.length = times.end - times.start;
        } else {
            times.start = time;
            times.end = moved_end(time, times.length);
        }
        if times.untimed {
            times.untimed = false;
            self.time_button(form, false)?;
        }
        // The hours' list shows it, as a list does an item it is given:
        // from it on, or to its last page [measured: case:timetyped#930p,
        // #045].
        times.show_hour(if times.editing_end { times.end } else { times.start } / 60);
        times.unlabelled = [false; 2];
        times.choose_shown();
        self.time_labels(form, times, true)?;
        self.draw_time_lists(form, times)
    }

    /// Where in a form's window the pen was lifted, if it was dragged.
    fn dragged_to(&self, form: u32) -> Result<Option<(i32, i32)>, Stop> {
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        Ok(self.drag_samples().last().map(|&(x, y)| (x - left, y - top)))
    }

    /// The pen put down in the dialog followed till it is lifted: over a
    /// list, the row under it inverted in place of the one chosen, the
    /// times as they were till then; else as over any dialog's controls
    /// [measured: case:corpus/helddate].
    fn select_time_held(&mut self, form: u32, times: &mut Times, point: (i32, i32)) -> Answer {
        let line = Self::measured(BOLD, b"")?.1;
        for (list, chosen) in [(HOURS, times.chosen[0].map(|hour| hour - times.top)), (MINUTES, times.chosen[1])] {
            let at = self.time_control(form, list)?;
            let bounds @ [left, top, width, height] = self.rect_at(at + 2)?;
            if !Self::contains(bounds, point) {
                continue;
            }
            // On an arrow's square, no row is.
            let down = point.1 - top;
            let arrow = list == HOURS
                && point.0 > left + width - ARROW_SIDE
                && (down < ARROW_SIDE && times.top > 0
                    || down > height - ARROW_SIDE && times.top + height / line < 24);
            // The square inverted, as any list's is.
            if arrow {
                let square = arrow_square(bounds, down < ARROW_SIDE);
                return self
                    .held_over(
                        form,
                        point,
                        None,
                        |at| Self::contains(square, at).then_some(0),
                        |engine, _| engine.rectangle_in_draw(square, 0, Mode::Invert),
                    )
                    .map(|_| ());
            }
            if list == HOURS {
                return self.hours_followed(form, times, bounds);
            }
            let rows = height / line;
            let chosen = chosen.filter(|row| (0..rows).contains(row));
            return self
                .held_over(
                    form,
                    point,
                    chosen,
                    |at| Self::contains([left, top, width, rows * line], at).then(|| (at.1 - top) / line),
                    |engine, row| {
                        engine.rectangle_in_draw([left, top + row * line, width, line], 0, Mode::Invert)
                    },
                )
                .map(|_| ());
        }
        self.dialog_held(form, point).map(|_| ())
    }

    /// The pen put down on the hours followed till it is lifted, as on any
    /// list (`list_followed`): held above or below them they scroll, an
    /// hour at a time, and stay so [read out: +$41FD4; measured:
    /// case:corpus/crosstime]. Shown at the end as they were at first, but
    /// for that.
    fn hours_followed(&mut self, form: u32, times: &mut Times, bounds: [i32; 4]) -> Answer {
        const REPEAT: u32 = 21;
        const SOONER: u32 = 3;
        let was = std::mem::replace(&mut self.draw, form);
        let [left, top, width, height] = bounds;
        let line = Self::measured(BOLD, b"")?.1;
        let rows = height / line;
        let invert = |engine: &mut Self, row: Option<i32>| match row {
            Some(row) => engine.rectangle_in_draw([left, top + row * line, width, line], 0, Mode::Invert),
            None => Ok(()),
        };
        let chosen = |times: &Times| times.chosen[0].map(|hour| hour - times.top).filter(|row| (0..rows).contains(row));
        // The row under the pen inverted; none yet, the hour chosen is.
        let (mut shown, mut selected) = (chosen(times), true);
        let (mut delay, mut since) = (REPEAT, self.events.ticks);
        loop {
            self.pictures_taken(Some(self.events.ticks))?;
            let ((x, y), down) = self.pen_followed()?;
            let above = y < top;
            let end = if above { 0 } else { rows - 1 };
            let more = if above { times.top > 0 } else { times.top + rows < 24 };
            let by = x > left && x <= left + width && (above || y >= top + height);
            let to = if Self::contains([left, top, width, rows * line], (x, y)) {
                (delay, since) = (REPEAT, self.events.ticks);
                selected = false;
                Some((y - top) / line)
            } else if by && more {
                if self.events.ticks - since > delay {
                    times.top += if above { -1 } else { 1 };
                    let hour = times.chosen[0].filter(|_| !selected);
                    if hour.is_some() {
                        times.chosen[0] = None;
                    }
                    let drawn = self.draw_time_lists(form, times);
                    times.chosen[0] = times.chosen[0].or(hour);
                    drawn?;
                    shown = None;
                    (delay, since) = (delay.saturating_sub(SOONER), self.events.ticks);
                }
                selected = false;
                Some(end)
            } else {
                None
            };
            if to != shown && !selected {
                invert(self, shown)?;
                invert(self, to)?;
                shown = to;
            }
            if !down {
                break;
            }
            self.events.ticks += 1;
        }
        self.track_pen();
        if !selected {
            invert(self, shown)?;
            invert(self, chosen(times))?;
        }
        self.draw = was;
        Ok(())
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
        let dragged = self.dragged_to(form)?;
        for list in [HOURS, MINUTES] {
            let at = self.time_control(form, list)?;
            let bounds @ [_, top, _, _] = self.rect_at(at + 2)?;
            if !inside(bounds) {
                continue;
            }
            // A minute with no time: a sound, and nothing else [read out:
            // +$49E48; measured: case:dateminute#minute, #dragged].
            if list == MINUTES && times.untimed {
                return Ok(None);
            }
            let row = (y - top) / line;
            // The hours' arrows, in the first and last rows' right: a page
            // up or down, the hours shown again. Where there is no arrow
            // there, nothing: the last row's, the list at its end
            // [measured: case:datetime#down2].
            let [left, _, width, height] = bounds;
            let rows = height / line;
            // So the first row's, the list at its top [measured:
            // case:datetimelate#up3]. The first row above the arrow down,
            // its last row's hour [read out: +$41D12; measured:
            // case:timetapped#seven].
            if list == HOURS && x > left + width - ARROW_SIDE {
                let page = rows - PAGE_LESS;
                let to = if y - top < ARROW_SIDE {
                    Some((times.top - page).max(0))
                } else if y - top > height - ARROW_SIDE {
                    Some((times.top + page).min(24 - rows))
                } else {
                    None
                };
                if let Some(to) = to {
                    // Lifted off its square, nothing [read out: +$41EB2].
                    let square = arrow_square(bounds, y - top < ARROW_SIDE);
                    if to != times.top && dragged.is_none_or(|up| Self::contains(square, up)) {
                        times.top = to;
                        self.draw_time_lists(form, times)?;
                    }
                    return Ok(None);
                }
            }
            // The row it is lifted on chosen, and lifted off the list,
            // nothing [measured: case:timedrag].
            let row = match dragged {
                Some(up) if !Self::contains(bounds, up) => return Ok(None),
                Some((_, up)) => (up - top) / line,
                None => row,
            };
            // A list's row or a button begins the typing again [read out:
            // +$49FD4, +$4A120; measured: case:timetapped#zero].
            times.typed.clear();
            if list == HOURS {
                times.chosen[0] = Some((times.top + row) % 24);
            } else {
                times.chosen[1] = Some(row);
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
                let early = end < times.start;
                if early {
                    end = times.start;
                }
                times.end = end;
                times.length = end - times.start;
                times.unlabelled[1] = false;
                if early {
                    times.choose_shown();
                }
                self.time_labels(form, times, true)?;
                self.draw_time_lists(form, times)?;
                return Ok(None);
            }
            let (hour, minute) = (times.start / 60, times.start % 60);
            times.start = if list == HOURS {
                (times.top + row) % 24 * 60 + minute
            } else {
                hour * 60 + row * 5
            };
            times.end = moved_end(times.start, times.length);
            if times.untimed {
                times.choose_shown();
            }
            times.untimed = false;
            times.unlabelled = [false; 2];
            self.time_labels(form, times, true)?;
            self.draw_time_lists(form, times)?;
            return Ok(None);
        }
        for (_, at) in self.controls(form)? {
            let id = self.read16(at)?;
            if self.control_attr(at)? & USABLE == 0 || !inside(self.rect_at(at + 2)?) {
                continue;
            }
            // Lifted off it, nothing, as in any dialog [measured:
            // case:dialogdrag].
            let button = self.rect_at(at + 2)?;
            if dragged.is_some_and(|up| !Self::contains(button, up)) {
                return Ok(None);
            }
            times.typed.clear();
            return match id {
                OK => Ok(Some(true)),
                CANCEL => Ok(Some(false)),
                START | END => self.time_pushed(form, times, id).map(|()| None),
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

    /// A push button: on, the other off, and the lists showing
    /// its time; with no time, the times as they were given
    /// [measured: case:datetime#end, the end tapped with no time].
    fn time_pushed(&mut self, form: u32, times: &mut Times, id: u16) -> Answer {
        let at = self.time_control(form, id)?;
        let had_none = times.untimed;
        if had_none || times.editing_end != (id == END) {
            times.editing_end = id == END;
            times.choose_shown();
        }
        times.untimed = false;
        for (button, on) in [(START, id == START), (END, id == END)] {
            let control = self.time_control(form, button)?;
            if self.control_attr(control)? & ON != 0 && !on {
                self.set_control_attr(control, ON, false)?;
                self.redraw_control(control, true)?;
            }
        }
        if had_none {
            times.unlabelled = [false; 2];
            self.time_labels(form, times, true)?;
        }
        self.set_control_attr(at, ON, true)?;
        self.redraw_control(at, true)?;
        self.draw_time_lists(form, times)?;
        Ok(())
    }

    /// No Time tapped with a time: none, neither push button on.
    fn no_time(&mut self, form: u32, times: &mut Times) -> Answer {
        if times.untimed {
            return Ok(());
        }
        times.untimed = true;
        times.editing_end = false;
        times.unlabelled = [true; 2];
        times.chosen = [None; 2];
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
        let twelve_hours = !listed_of_24(self.time_format());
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
                    (shown_hour.to_string(), times.chosen[0] == Some(hour), after)
                } else {
                    (format!("{:02}", row * 5), times.chosen[1] == Some(row), "")
                };
                let (wide, _) = Self::measured(BOLD, text.as_bytes())?;
                let text = format!("{text}{after}");
                let right = if list == HOURS { HOURS_RIGHT } else { MINUTES_RIGHT };
                self.draw_text(BOLD, text.as_bytes(), (left + right - wide, y), Ink::Paint)?;
                if list == MINUTES && (row == 0 || row == 6) {
                    let [x, down, side] = MARK;
                    self.rectangle_in_draw([left + x, y + down, side, side], 0, Mode::Draw)?;
                }
                if chosen {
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
