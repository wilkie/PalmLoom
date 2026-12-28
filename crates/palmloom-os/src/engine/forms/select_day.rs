//! `SelectDay`, the System's dialog for choosing a date.

use super::super::events::{PAGE_DOWN, PAGE_UP};
use super::super::font::Ink;
use super::super::time::{DAY, date_of, days_in, days_to, weekday};
use super::super::window::Mode;
use super::super::{Answer, Engine, Stop, fault};
use super::{CONTROL, CONTROL_GROUP, GADGET, LABEL, Next, ON, TITLE, USABLE};

/// The System's form, its year's label, its arrows, its months' push
/// buttons' group, its Cancel, and its days' gadget.
const FORM: u16 = 10100;
const YEAR: u16 = 10102;
const MONTHS: u8 = 1;
const CANCEL: u16 = 10119;
const EARLIER: u16 = 10103;
const LATER: u16 = 10104;

/// The years the page keys reach [read out: +$491BE, +$49216].
const YEARS: std::ops::RangeInclusive<i16> = 1904..=2031;

/// The button shown for each way of choosing: Today, This Week, This
/// Month [measured: case:dategoto, the week view's This Week].
const SHOWN: [u16; 3] = [10118, 10121, 10122];

/// The date chosen, and the month shown.
struct Chosen {
    by: u8,
    month: i16,
    day: i16,
    year: i16,
    shown: (i16, i16),
    /// How long the pen is held, in ticks, on the tap being taken.
    held: u32,
}

impl Engine {
    /// `Boolean SelectDay(const SelectDayType selectDayBy, Int16 *month,
    /// Int16 *day, Int16 *year, const Char *title)`: the System's form
    /// 10100, its title the one given, its year's label the year, the
    /// month's push button on, and the button for the way of choosing
    /// shown, done as a dialog [measured: case:dategoto, its trace].
    /// Cancel answers false, the date left as it was.
    pub(in super::super) fn select_day(&mut self) -> Answer {
        let by = self.byte(self.cpu.registers.sp())?;
        let (month_at, day_at, year_at) = (self.arg32(2)?, self.arg32(6)?, self.arg32(10)?);
        let title = self.arg32(14)?;
        let chosen = Chosen {
            by,
            month: self.read16(month_at)? as i16,
            day: self.read16(day_at)? as i16,
            year: self.read16(year_at)? as i16,
            shown: (0, 0),
            held: 0,
        };
        let mut chosen = Chosen {
            shown: (chosen.year, chosen.month),
            ..chosen
        };
        let Some(&shown) = SHOWN.get(usize::from(by)) else {
            return fault(format!("SelectDay by {by}: none such"));
        };
        if !(1..=12).contains(&chosen.month) {
            return fault(format!("SelectDay of month {}", chosen.month));
        }
        self.init_form(FORM)?;
        let form = self.cpu.registers.a[0];
        for index in 0..self.object_count(form)? {
            match self.object(form, index)? {
                (TITLE, at) => self.write32(at + 8, title)?,
                (LABEL, at) if self.read16(at)? == YEAR => {
                    let text = chosen.year.to_string();
                    let to = self.read32(at + 10)?;
                    self.write(to, text.as_bytes())?;
                    self.write(to + text.len() as u32, &[0])?;
                }
                (CONTROL, at) => {
                    let id = self.read16(at)?;
                    if self.byte(at + CONTROL_GROUP)? == MONTHS && id == chosen.month as u16 {
                        self.set_control_attr(at, ON, true)?;
                    }
                    if id == shown {
                        self.set_control_attr(at, USABLE, true)?;
                    }
                }
                _ => {}
            }
        }
        let answer = self.select_day_dialog(form, &mut chosen)?;
        self.delete_form(form)?;
        if answer {
            self.write16(month_at, chosen.month as u16)?;
            self.write16(day_at, chosen.day as u16)?;
            self.write16(year_at, chosen.year as u16)?;
        }
        self.cpu.registers.d[0] = u32::from(answer);
        Ok(())
    }

    /// The dialog drawn, and the pen followed until it is done: whether a
    /// date was chosen.
    fn select_day_dialog(&mut self, form: u32, chosen: &mut Chosen) -> Result<bool, Stop> {
        let was = self.forms.active;
        self.dispose_menu()?;
        self.set_active_form(form)?;
        self.draw_form(form)?;
        self.draw_days(form, chosen)?;
        self.events_taken_by_dialog();
        let ([left, top, _, _], _) = self.window_rectangles(form)?;
        let (answer, point) = loop {
            let (x, y) = match self.dialog_next()? {
                Next::Tap(x, y) => (x, y),
                Next::Keys(keys) if self.picker_left(&keys)? => break (false, (0, 0)),
                Next::Keys(keys) => {
                    self.day_keys(form, chosen, &keys)?;
                    continue;
                }
            };
            chosen.held = self.held_ticks();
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
            if let Some(answer) = self.select_day_tap(form, chosen, point)? {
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
}

impl Engine {
    /// Keys given to the dialog: the page keys a month back or on, as the
    /// button goes down and as it is let go, the month's push button on
    /// and the year's label drawn, from 1904 to 2031 [read out: +$491A4;
    /// measured: case:pickerkeys#day up, #day down]; others dropped.
    fn day_keys(&mut self, form: u32, chosen: &mut Chosen, keys: &[[u16; 3]]) -> Answer {
        for &[key, _, _] in keys {
            if ![PAGE_UP, PAGE_DOWN].contains(&key) {
                continue;
            }
            for _ in 0..2 {
                let (year, month) = chosen.shown;
                let shown = match (key, month) {
                    (PAGE_UP, 1) => (year - 1, 12),
                    (PAGE_UP, _) => (year, month - 1),
                    (_, 12) => (year + 1, 1),
                    _ => (year, month + 1),
                };
                if !YEARS.contains(&shown.0) {
                    continue;
                }
                chosen.shown = shown;
                for (_, at) in self.controls(form)? {
                    if self.byte(at + CONTROL_GROUP)? == MONTHS {
                        let on = self.read16(at)? == shown.1 as u16;
                        self.set_control_value(at, on)?;
                    }
                }
                self.redraw_days(form, chosen)?;
                self.set_year_label(form, shown.0)?;
            }
        }
        Ok(())
    }

    /// A tap in the dialog, at a point in its window: whether it is done,
    /// and if so whether a date was chosen [measured: case:dategoto].
    fn select_day_tap(
        &mut self,
        form: u32,
        chosen: &mut Chosen,
        (x, y): (i32, i32),
    ) -> Result<Option<bool>, Stop> {
        let [left, top, wide, high] = self.days_gadget(form)?;
        if (left..left + wide).contains(&x) && (top..top + high).contains(&y) {
            // A day: chosen, and the dialog done. Its number is counted
            // from where the first falls in the month the date chosen is
            // in, not the month shown: in February after January, the
            // place of the 11th gives the 7th [measured:
            // case:dategoto#chosen]. Before the first is the month
            // before's last [measured: case:dategoto#d3].
            // The weekdays' initials: nothing [measured:
            // case:dategotomore#initials].
            if y - top < WEEK_HIGH {
                return Ok(None);
            }
            // Dragged, the day it is lifted on, and off the days, none
            // [measured: case:daydragged].
            let ([window_left, window_top, _, _], _) = self.window_rectangles(form)?;
            let up = self.drag_samples().last().map(|&(x, y)| (x - window_left, y - window_top));
            let (x, y) = up.unwrap_or((x, y));
            if !(left..left + wide).contains(&x) || !(top + WEEK_HIGH..top + high).contains(&y) {
                return Ok(None);
            }
            let cell = i64::from((y - top) / WEEK_HIGH - 1) * 7 + i64::from((x - left) / DAY_WIDE);
            let day = cell
                - first_column(i64::from(chosen.year), i64::from(chosen.month), self.week_start());
            let (year, month) = (i64::from(chosen.shown.0), i64::from(chosen.shown.1));
            // Past the month's last day: nothing [measured:
            // case:dategotomore#past, the row below its last week].
            if day >= days_in(month, year) {
                return Ok(None);
            }
            let mut days = days_to(year, month, 1) + day;
            // Choosing a week, the day of it on the weekday of the date
            // chosen before: a Thursday stays a Thursday [measured:
            // case:dategoto#s0 to #s4, the day view after].
            if chosen.by == 1 {
                let was = days_to(
                    i64::from(chosen.year),
                    i64::from(chosen.month),
                    i64::from(chosen.day),
                );
                let start = self.week_start();
                let column = |days: i64| (weekday(days) - start).rem_euclid(7);
                days += column(was) - column(days);
            }
            let (year, month, day) = date_of(days);
            (chosen.year, chosen.month, chosen.day) = (year as i16, month as i16, day as i16);
            return Ok(Some(true));
        }
        let mut tapped = None;
        for (_, at) in self.controls(form)? {
            let id = self.read16(at)?;
            if self.control_attr(at)? & USABLE == 0 {
                continue;
            }
            let [c_left, c_top, c_wide, c_high] = self.rect_at(at + 2)?;
            if (c_left..c_left + c_wide).contains(&x) && (c_top..c_top + c_high).contains(&y) {
                tapped = Some((id, at));
            }
        }
        // On none of its controls: nothing [measured:
        // case:dategotomore#nothing, right of Today].
        let Some((id, at)) = tapped else {
            return Ok(None);
        };
        // Lifted off it, nothing [measured: case:daydragged#onto, from
        // Cancel to a day]; a year's arrow, which repeats, not measured.
        if let Some(&(up_x, up_y)) = self.drag_samples().last() {
            let ([window_left, window_top, _, _], _) = self.window_rectangles(form)?;
            let on = Self::contains(self.rect_at(at + 2)?, (up_x - window_left, up_y - window_top));
            if !on && [EARLIER, LATER].contains(&id) {
                return fault("SelectDay's year arrow dragged off: not measured");
            }
            if !on {
                return Ok(None);
            }
        }
        match id {
            CANCEL => Ok(Some(false)),
            _ if id == SHOWN[usize::from(chosen.by)] => {
                let (year, month, day) = date_of(i64::from(self.seconds_now()) / DAY);
                (chosen.year, chosen.month, chosen.day) = (year as i16, month as i16, day as i16);
                Ok(Some(true))
            }
            // The later year's arrow, a repeating button: a year later for
            // each repeat, the year's label and the days drawn again
            // [measured: case:dategoto#year, the pen held on it 600 ms:
            // 1998 to 2002].
            LATER => {
                chosen.shown.0 += super::repeats(chosen.held) as i16;
                self.set_year_label(form, chosen.shown.0)?;
                self.redraw_days(form, chosen)?;
                Ok(None)
            }
            // The earlier year's arrow, as the later's: a year earlier,
            // the day chosen not shown in it [measured:
            // case:dategotomore#earlier, 1998 to 1997].
            EARLIER => {
                chosen.shown.0 -= super::repeats(chosen.held) as i16;
                self.set_year_label(form, chosen.shown.0)?;
                self.redraw_days(form, chosen)?;
                Ok(None)
            }
            // Choosing a month, a month's push button chooses it, in the
            // year shown, and the dialog is done [measured:
            // case:datemonthgoto#chosen, February's month view]; the day
            // kept, or the month's last where it has no such day [read
            // out: +$49418].
            1..=12 if chosen.by == 2 && self.byte(at + CONTROL_GROUP)? == MONTHS => {
                let month = id as i16;
                let last = days_in(i64::from(month), i64::from(chosen.shown.0));
                chosen.day = chosen.day.min(last as i16);
                (chosen.year, chosen.month) = (chosen.shown.0, month);
                Ok(Some(true))
            }
            1..=12 if self.byte(at + CONTROL_GROUP)? == MONTHS => {
                self.dialog_control_at(form, (x, y))?;
                chosen.shown.1 = id as i16;
                self.redraw_days(form, chosen)?;
                Ok(None)
            }
            _ => fault(format!("SelectDay: control {id} tapped: not measured")),
        }
    }

    /// The year's label set to a year and drawn over, as `FrmCopyLabel`
    /// draws.
    fn set_year_label(&mut self, form: u32, year: i16) -> Answer {
        for index in 0..self.object_count(form)? {
            if let (LABEL, at) = self.object(form, index)?
                && self.read16(at)? == YEAR
            {
                let text = year.to_string();
                let to = self.read32(at + 10)?;
                self.write(to, text.as_bytes())?;
                self.write(to + text.len() as u32, &[0])?;
                let was = self.draw;
                self.draw = form;
                let done = self.draw_object(form, LABEL, at);
                self.draw = was;
                return done;
            }
        }
        Ok(())
    }

    /// The days erased and drawn again, for another month.
    fn redraw_days(&mut self, form: u32, chosen: &Chosen) -> Answer {
        let rect = self.days_gadget(form)?;
        let was = self.draw;
        self.draw = form;
        self.rectangle_in_draw(rect, 0, Mode::Erase)?;
        self.draw = was;
        self.draw_days(form, chosen)
    }

    /// The days' gadget's rectangle, in the dialog's window.
    fn days_gadget(&self, form: u32) -> Result<[i32; 4], Stop> {
        for index in 0..self.object_count(form)? {
            if let (GADGET, at) = self.object(form, index)? {
                return self.rect_at(at + 4);
            }
        }
        fault("SelectDay's form without its gadget")
    }
}

/// The column of a month's first day, from the first of the week.
fn first_column(year: i64, month: i64, start: i64) -> i64 {
    (weekday(days_to(year, month, 1)) - start).rem_euclid(7)
}

/// The days' gadget: a row of the weekdays' initials, bold, then a row a
/// week, each ten high, each day twenty wide, its number right of its
/// middle [measured: case:dategoto].
const DAY_WIDE: i32 = 20;
const WEEK_HIGH: i32 = 10;
const INITIAL_RIGHT: i32 = 16;
const NUMBER_RIGHT: i32 = 15;
const NUMBER_DOWN: i32 = 0;
const BOLD: u8 = 1;
const STANDARD: u8 = 0;
/// The System's string of the weekdays' names, each four characters.
const WEEKDAYS: u16 = 10000;
/// Today's marks, either side of its day, and how far in each is.
const TODAY: [(u8, i32); 2] = [(b'(', 1), (b')', 16)];
/// The week chosen inverted, rounded so [measured: case:dategoto].
const CHOSEN_CORNERS: u16 = 4;

impl Engine {
    /// The days of the month shown drawn in the dialog's gadget.
    fn draw_days(&mut self, form: u32, chosen: &Chosen) -> Answer {
        let [left, top, wide, _] = self.days_gadget(form)?;
        let Some(names) = self.any_resource(*b"tSTR", WEEKDAYS) else {
            return fault("SelectDay: the weekdays' names, none");
        };
        let was = self.draw;
        self.draw = form;
        for column in 0..7 {
            let day = (self.week_start() + column).rem_euclid(7) as usize;
            let Some(&initial) = names.get(day * 4) else {
                return fault("SelectDay: the weekdays' names, short");
            };
            let (width, _) = Self::measured(BOLD, &[initial])?;
            let x = left + DAY_WIDE * column as i32 + INITIAL_RIGHT - width;
            self.draw_text(BOLD, &[initial], (x, top), Ink::Paint)?;
        }
        let (year, month) = (i64::from(chosen.shown.0), i64::from(chosen.shown.1));
        let first = first_column(year, month, self.week_start());
        let place = |day: i64| {
            let cell = first + day - 1;
            (
                left + DAY_WIDE * (cell % 7) as i32,
                top + WEEK_HIGH * (1 + cell / 7) as i32,
            )
        };
        for day in 1..=days_in(month, year) {
            let text = day.to_string();
            let (width, _) = Self::measured(STANDARD, text.as_bytes())?;
            let (x, y) = place(day);
            self.draw_text(
                STANDARD,
                text.as_bytes(),
                (x + NUMBER_RIGHT - width, y + NUMBER_DOWN),
                Ink::Paint,
            )?;
        }
        let (today_year, today_month, today) = date_of(i64::from(self.seconds_now()) / DAY);
        if (today_year, today_month) == (year, month) {
            let (x, y) = place(today);
            for (mark, inset) in TODAY {
                self.draw_text(STANDARD, &[mark], (x + inset, y), Ink::Paint)?;
            }
        }
        match chosen.by {
            // The day or week chosen inverted only in its own month: a
            // day its place, a week the gadget's width [measured:
            // case:dategoto#goto, #dgoto].
            0 | 1 if chosen.shown != (chosen.year, chosen.month) => {}
            // A month: nothing inverted, today's marks only [measured:
            // case:datemonthgoto#goto, #feb].
            2 => {}
            0 => {
                let (x, y) = place(i64::from(chosen.day));
                self.rectangle_in_draw(
                    [x, y, DAY_WIDE, WEEK_HIGH + 1],
                    CHOSEN_CORNERS,
                    Mode::Invert,
                )?;
            }
            1 => {
                let (_, y) = place(i64::from(chosen.day));
                self.rectangle_in_draw(
                    [left, y, wide, WEEK_HIGH + 1],
                    CHOSEN_CORNERS,
                    Mode::Invert,
                )?;
            }
            _ => {
                self.draw = was;
                return fault(format!(
                    "SelectDay by {}: its choice drawn, not measured",
                    chosen.by
                ));
            }
        }
        self.draw = was;
        Ok(())
    }
}
