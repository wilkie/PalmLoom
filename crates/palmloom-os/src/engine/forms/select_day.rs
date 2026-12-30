//! `SelectDay`, the System's dialog for choosing a date.

use super::super::events::{PAGE_DOWN, PAGE_UP};
use super::super::font::Ink;
use super::super::system::on_button;
use super::super::time::{DAY, date_of, days_in, days_to, weekday};
use super::super::window::Mode;
use super::super::{Answer, Engine, Stop, fault};
use super::{Acted, CONTROL, CONTROL_GROUP, GADGET, LABEL, Next, ON, TITLE, USABLE};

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
                Next::Left => break (false, (0, 0)),
                Next::Keys(keys) if self.picker_left(&keys)? => break (false, (0, 0)),
                Next::Keys(keys) => {
                    self.day_keys(form, chosen, &keys)?;
                    continue;
                }
            };
            let point = (i32::from(x) - left, i32::from(y) - top);
            if self.year_arrow_held(form, chosen, point)? {
                continue;
            }
            self.select_day_held(form, chosen, point)?;
            if on_button(x, y) {
                self.take_pen_up();
                if self.button_leaves(x, y) == Some(true) {
                    self.left_by_button(x, y)?;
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

    /// The arrows by the year, repeating buttons: a year later or earlier
    /// for each repeat, as it comes, the year's label and the days drawn
    /// again, the day chosen not shown in another year [measured:
    /// case:dategoto#year, case:dategotomore#earlier, case:yeardragoff].
    fn year_arrow_held(&mut self, form: u32, chosen: &mut Chosen, point: (i32, i32)) -> Result<bool, Stop> {
        for (_, at) in self.controls(form)? {
            let by = match self.read16(at)? {
                EARLIER => -1,
                LATER => 1,
                _ => continue,
            };
            if self.control_attr(at)? & USABLE == 0 || !Self::contains(self.rect_at(at + 2)?, point) {
                continue;
            }
            self.repeat_held(form, at, Acted::AsItComes, |engine| {
                chosen.shown.0 += by;
                engine.set_year_label(form, chosen.shown.0)?;
                engine.redraw_days(form, chosen)
            })?;
            return Ok(true);
        }
        Ok(false)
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
            // A day: chosen, and the dialog done, counted in the month
            // shown [read out: +$4CFEA to +$4D014, +$4D1B2; measured:
            // case:dayplaces#11th]. Before the first is the month
            // before's last [measured: case:dategoto#d3], and after the
            // last, in its week, the month after's first [measured:
            // case:dayplaces#after].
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
            let (year, month) = (i64::from(chosen.shown.0), i64::from(chosen.shown.1));
            let first = first_column(year, month, self.week_start());
            let day = cell - first;
            // Past the month's last week: nothing [measured:
            // case:dategotomore#past, the row below it].
            if cell / 7 > (first + days_in(month, year) - 1) / 7 {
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
        // Cancel to a day].
        if let Some(&(up_x, up_y)) = self.drag_samples().last() {
            let ([window_left, window_top, _, _], _) = self.window_rectangles(form)?;
            let on = Self::contains(self.rect_at(at + 2)?, (up_x - window_left, up_y - window_top));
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

/// The height of a week in the dialog, and a day's width: its gadget's
/// sevenths [measured: case:dategoto].
const DAY_WIDE: i32 = 20;
const WEEK_HIGH: i32 = 10;
const BOLD: u8 = 1;
const STANDARD: u8 = 0;
/// The System's string of the weekdays' names, each four characters.
const WEEKDAYS: u16 = 10000;
/// The day or week chosen inverted, rounded so [measured: case:dategoto].
const CHOSEN_CORNERS: u16 = 4;
/// No cell chosen [read out: Palm III ROM 3.0 +$44C2E].
const NO_CELL: i32 = -32;

/// A `DaySelectorType`'s fields.
const VISIBLE: u32 = 8;
const SHOWN_MONTH: u32 = 10;
const SHOWN_YEAR: u32 = 12;
const SELECTED: u32 = 14;
const SELECTED_DAY: u32 = 20;
const SELECTED_MONTH: u32 = 22;
const SELECTED_YEAR: u32 = 24;
const SELECT_BY: u32 = 28;

const PEN_DOWN: u16 = 1;
const DAY_SELECT: u16 = 20;

/// The days of a month in a rectangle: the year and month shown, the date
/// chosen, and whether a day, its week or its month is.
struct Days {
    rect: [i32; 4],
    shown: (i64, i64),
    date: (i64, i64, i64),
    by: u8,
    start: i64,
}

impl Days {
    /// A seventh of its width, a day's, and of its height, a week's.
    fn cell_size(&self) -> (i32, i32) {
        (self.rect[2] / 7, self.rect[3] / 7)
    }

    fn first(&self) -> i32 {
        first_column(self.shown.0, self.shown.1, self.start) as i32
    }

    fn count(&self) -> i32 {
        days_in(self.shown.1, self.shown.0) as i32
    }

    /// The cell of the date chosen, none in another month [measured:
    /// case:dategoto#goto, #dgoto].
    fn chosen(&self) -> i32 {
        if self.shown == (self.date.0, self.date.1) {
            self.first() + self.date.2 as i32 - 1
        } else {
            NO_CELL
        }
    }

    /// The days' own rectangle, from the first week to the last.
    fn weeks(&self) -> [i32; 4] {
        let [left, top, wide, _] = self.rect;
        let (_, high) = self.cell_size();
        [left, top + high, wide, high * ((self.first() + self.count() - 1) / 7 + 1)]
    }

    /// The cell at a point: choosing a week, in the column of the cell
    /// before [read out: Palm III ROM 3.0 +$44F62].
    fn cell_at(&self, (x, y): (i32, i32), before: i32) -> i32 {
        let (wide, high) = self.cell_size();
        let cell = ((y - self.rect[1]) / high - 1) * 7 + (x - self.rect[0]) / wide;
        if self.by == 1 { cell - cell % 7 + before % 7 } else { cell }
    }
}

impl Engine {
    /// The days the dialog shows, in its gadget.
    fn dialog_days(&self, form: u32, chosen: &Chosen) -> Result<Days, Stop> {
        Ok(Days {
            rect: self.days_gadget(form)?,
            shown: (i64::from(chosen.shown.0), i64::from(chosen.shown.1)),
            date: (
                i64::from(chosen.year),
                i64::from(chosen.month),
                i64::from(chosen.day),
            ),
            by: chosen.by,
            start: self.week_start(),
        })
    }

    /// The pen put down in the dialog followed till it is lifted: over the
    /// days, the one under it inverted in place of the one chosen; else as
    /// over any dialog's controls [measured: case:corpus/helddate2].
    fn select_day_held(&mut self, form: u32, chosen: &Chosen, point: (i32, i32)) -> Answer {
        let days = self.dialog_days(form, chosen)?;
        if !Self::contains(days.weeks(), point) {
            return self.dialog_held(form, point).map(|_| ());
        }
        let was = days.chosen();
        self.held_over(
            form,
            point,
            Some(was),
            |at| Self::contains(days.weeks(), at).then(|| days.cell_at(at, was)),
            |engine, cell| engine.invert_cell(&days, cell),
        )
        .map(|_| ())
    }

    /// The days of the month shown drawn in the dialog's gadget.
    fn draw_days(&mut self, form: u32, chosen: &Chosen) -> Answer {
        let days = self.dialog_days(form, chosen)?;
        let was = self.draw;
        self.draw = form;
        let drawn = self.draw_days_of(&days);
        self.draw = was;
        drawn
    }

    /// A row of the weekdays' initials, bold, then a row a week, each a
    /// seventh of the height, each day a seventh of the width, its number
    /// ending as far right of its middle as two digits are wide; today
    /// marked either side; the day or week chosen inverted [read out: Palm
    /// III ROM 3.0 +$44C48; measured: case:dategoto, case:daycalls].
    fn draw_days_of(&mut self, days: &Days) -> Answer {
        let Some(names) = self.any_resource(*b"tSTR", WEEKDAYS) else {
            return fault("the weekdays' names, none");
        };
        let [left, top, _, _] = days.rect;
        let (day_wide, week_high) = days.cell_size();
        let inset = |font: u8| -> Result<i32, Stop> {
            let (digit, _) = Self::measured(font, b"0")?;
            Ok((day_wide - 2 * digit) / 2)
        };
        let (bold, standard) = (inset(BOLD)?, inset(STANDARD)?);
        for column in 0..7 {
            let day = (days.start + i64::from(column)).rem_euclid(7) as usize;
            let Some(&initial) = names.get(day * 4) else {
                return fault("the weekdays' names, short");
            };
            let (width, _) = Self::measured(BOLD, &[initial])?;
            let x = left + day_wide * (column + 1) - bold - width;
            self.draw_text(BOLD, &[initial], (x, top), Ink::Paint)?;
        }
        let first = days.first();
        let place = |day: i32| {
            let cell = first + day - 1;
            (left + day_wide * (cell % 7), top + week_high * (1 + cell / 7))
        };
        for day in 1..=days.count() {
            let text = day.to_string();
            let (width, _) = Self::measured(STANDARD, text.as_bytes())?;
            let (x, y) = place(day);
            let x = x + day_wide - standard - width;
            self.draw_text(STANDARD, text.as_bytes(), (x, y), Ink::Paint)?;
        }
        let (year, month, today) = date_of(i64::from(self.seconds_now()) / DAY);
        if (year, month) == days.shown {
            let (x, y) = place(today as i32);
            self.draw_text(STANDARD, b"(", (x + 1, y), Ink::Paint)?;
            self.draw_text(STANDARD, b")", (x + day_wide - 4, y), Ink::Paint)?;
        }
        self.invert_cell(days, days.chosen())
    }

    /// A cell inverted, or its whole week; choosing a month, nothing
    /// [measured: case:datemonthgoto#goto, #feb].
    fn invert_cell(&mut self, days: &Days, cell: i32) -> Answer {
        if cell == NO_CELL || days.by == 2 {
            return Ok(());
        }
        let [left, top, wide, _] = days.rect;
        let (day_wide, week_high) = days.cell_size();
        let y = top + week_high * (cell / 7 + 1);
        let (x, wide) = match days.by {
            0 => (left + day_wide * (cell % 7), day_wide),
            1 => (left, wide),
            by => return fault(format!("days chosen by {by}: none such")),
        };
        self.rectangle_in_draw([x, y, wide, week_high + 1], CHOSEN_CORNERS, Mode::Invert)
    }

    /// A `DaySelectorType` in memory.
    fn days_at(&self, at: u32) -> Result<Days, Stop> {
        let word = |offset: u32| -> Result<i64, Stop> { Ok(i64::from(self.read16(at + offset)? as i16)) };
        let days = Days {
            rect: self.rect_at(at)?,
            shown: (word(SHOWN_YEAR)?, word(SHOWN_MONTH)?),
            date: (word(SELECTED_YEAR)?, word(SELECTED_MONTH)?, word(SELECTED_DAY)?),
            by: self.byte(at + SELECT_BY)?,
            start: self.week_start(),
        };
        let (wide, high) = days.cell_size();
        if !(1..=12).contains(&days.shown.1) || wide < 1 || high < 1 {
            return fault("a DaySelectorType of no such month or no size: not measured");
        }
        Ok(days)
    }

    /// `void DayDrawDaySelector(const DaySelectorPtr selectorP)`, visible
    /// or not [measured: case:daycalls].
    pub(in super::super) fn day_draw_day_selector(&mut self) -> Answer {
        let days = self.days_at(self.arg32(0)?)?;
        self.draw_days_of(&days)
    }

    /// `void DayDrawDays(const DaySelectorPtr selectorP)`: a visible one's
    /// days, below the initials, erased and drawn, all clipped to them
    /// [read out: Palm III ROM 3.0 +$44EE2; measured: case:daycalls].
    pub(in super::super) fn day_draw_days(&mut self) -> Answer {
        let at = self.arg32(0)?;
        if self.byte(at + VISIBLE)? == 0 {
            return Ok(());
        }
        let days = self.days_at(at)?;
        let [left, top, wide, tall] = days.rect;
        let (_, high) = days.cell_size();
        let below = [left, top + high, wide, tall - high + 1];
        self.clipped_within(below, |engine| {
            engine.rectangle_in_draw(below, 0, Mode::Erase)?;
            engine.draw_days_of(&days)
        })
    }

    /// `Boolean DayHandleEvent(const DaySelectorPtr selectorP, const
    /// EventType *pEvent)`: the pen put down on a visible one's weeks
    /// followed till it is lifted, the day or week under it inverted.
    /// Lifted off them, the one chosen inverted again. Else it is chosen,
    /// in the month before or after where it is outside the one shown, and
    /// a `daySelectEvent` queued. Choosing a week, the weekday is the one
    /// chosen before; a month, the day of it, or its last [read out: Palm
    /// III ROM 3.0 +$44FB4; measured: case:daycalls].
    pub(in super::super) fn day_handle_event(&mut self) -> Answer {
        let (at, event) = (self.arg32(0)?, self.arg32(4)?);
        self.cpu.registers.d[0] = 0;
        if self.byte(at + VISIBLE)? == 0 || self.read16(event)? != PEN_DOWN {
            return Ok(());
        }
        let days = self.days_at(at)?;
        let down = (
            i32::from(self.read16(event + 4)? as i16),
            i32::from(self.read16(event + 6)? as i16),
        );
        if !Self::contains(days.weeks(), down) {
            return Ok(());
        }
        let (cell, point) = self.day_followed(&days, down)?;
        self.cpu.registers.d[0] = 1;
        if cell == NO_CELL {
            return self.invert_cell(&days, days.chosen());
        }
        self.day_chosen(at, &days, cell)?;
        let mut selected = [0; super::super::events::EVENT];
        selected[..2].copy_from_slice(&DAY_SELECT.to_be_bytes());
        selected[4..6].copy_from_slice(&(point.0 as i16).to_be_bytes());
        selected[6..8].copy_from_slice(&(point.1 as i16).to_be_bytes());
        // Its `useThisDate`; the selector and selection before it are not
        // written by the device.
        selected[14] = 1;
        self.enqueue(selected)
    }

    /// The pen followed over the days, the cell under it inverted: the one
    /// it is lifted on, or none, and the point.
    fn day_followed(&mut self, days: &Days, down: (i32, i32)) -> Result<(i32, (i32, i32)), Stop> {
        let (left, top) = self.draw_origin()?;
        let within = |(x, y): (i32, i32)| (x - i32::from(left), y - i32::from(top));
        let samples: Vec<_> = self.drag_samples().into_iter().map(within).collect();
        let (x, y) = self.track_pen();
        let up = within((i32::from(x), i32::from(y)));
        let was = days.chosen();
        let mut cell = days.cell_at(down, was);
        if cell != was {
            self.invert_cell(days, was)?;
            self.invert_cell(days, cell)?;
        }
        for (point, lifted) in samples.into_iter().map(|point| (point, false)).chain([(up, true)]) {
            let to = if Self::contains(days.weeks(), point) {
                days.cell_at(point, cell)
            } else {
                NO_CELL
            };
            if to != cell && (!lifted || to == NO_CELL) {
                self.invert_cell(days, cell)?;
                self.invert_cell(days, to)?;
                cell = to;
            }
        }
        Ok((cell, up))
    }

    /// A cell chosen: the selector's date changed to its.
    fn day_chosen(&mut self, at: u32, days: &Days, cell: i32) -> Answer {
        let mut cell = cell;
        if days.by == 1 {
            let (year, month, day) = days.date;
            cell = cell / 7 * 7 + weekday(days_to(year, month, day)) as i32;
        }
        self.write16(at + SELECTED_MONTH, days.shown.1 as u16)?;
        self.write16(at + SELECTED_YEAR, days.shown.0 as u16)?;
        let day = cell - days.first();
        if (0..days.count()).contains(&day) {
            if days.by != 2 {
                self.write16(at + SELECTED_DAY, day as u16 + 1)?;
            }
            return Ok(());
        }
        self.write16(at + SELECTED_DAY, 1)?;
        self.adjust_date_time(at + SELECTED, i64::from(day) * DAY)?;
        if days.by == 2 {
            let [month, year] = [SELECTED_MONTH, SELECTED_YEAR].map(|field| self.read16(at + field));
            let last = days_in(i64::from(month?), i64::from(year?));
            self.write16(at + SELECTED_DAY, days.date.2.min(last) as u16)?;
        }
        Ok(())
    }
}
