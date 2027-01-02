//! Dates and times converted, as `time` recorded them.
//!
//! Time is seconds from the first of January 1904. Every fourth year is a
//! leap year, 1900 and 2100 among them
//! [measured: case:time#days in month]. Nothing here reads a clock.

// Every routine ends with an answer, though some cannot fail.
#![allow(clippy::unnecessary_wraps)]

use super::events::TICKS_OWN;
use super::{Answer, CYCLES_PER_TICK, Engine, fault};

pub(super) const DAY: i64 = 86_400;
/// The first of January 1904 was a Friday.
const FIRST_WEEKDAY: i64 = 5;
/// The last day a `DateType` holds, the last of 2031: its year is seven
/// bits from 1904.
const LAST_DAY: i64 = 46_751;

fn leap(year: i64) -> bool {
    year.rem_euclid(4) == 0
}

/// The days of a month, from 1.
pub(super) fn days_in(month: i64, year: i64) -> i64 {
    match month {
        2 if leap(year) => 29,
        2 => 28,
        4 | 6 | 9 | 11 => 30,
        _ => 31,
    }
}

/// Days from the first of 1904. A month past the twelfth counts the whole
/// year before it, and a day nought is the day before the first
/// [measured: case:time#to seconds].
pub(super) fn days_to(year: i64, month: i64, day: i64) -> i64 {
    let years = year - 1904;
    let months: i64 = (1..month)
        .map(|month| days_in((month - 1) % 12 + 1, year))
        .sum();
    years * 365 + (years + 3).div_euclid(4) + months + day - 1
}

/// The year, month and day that many days from the first of 1904.
pub(super) fn date_of(mut days: i64) -> (i64, i64, i64) {
    let mut year = 1904;
    while days >= 365 + i64::from(leap(year)) {
        days -= 365 + i64::from(leap(year));
        year += 1;
    }
    let mut month = 1;
    while days >= days_in(month, year) {
        days -= days_in(month, year);
        month += 1;
    }
    (year, month, days + 1)
}

pub(super) fn weekday(days: i64) -> i64 {
    (days + FIRST_WEEKDAY).rem_euclid(7)
}

/// The day of the week, from Sunday, of a date the system works it out of,
/// there is such a day or not: by the years gone, a day for each fourth and
/// one less for each hundredth, and one more from March 2000 on; none of
/// a month there is none of [read out: Palm III ROM 3.0
/// +$43FA0; measured: case:shuffles].
fn weekday_of(month: u16, day: u16, year: u16) -> Option<i64> {
    const MONTHS: [u16; 12] = [4, 0, 6, 2, 4, 0, 2, 5, 1, 3, 6, 1];
    let before = *MONTHS.get(usize::from(month.checked_sub(1)?))?;
    let past = u16::from(year > 2000 || year == 2000 && month > 2);
    let years = year.wrapping_sub(u16::from(month < 3));
    let days = (years >> 2).wrapping_add(years).wrapping_sub(years / 100);
    Some(i64::from(days.wrapping_add(before).wrapping_add(day).wrapping_add(past) % 7))
}

impl Engine {
    fn word(&self, at: u32) -> Result<i64, super::Stop> {
        Ok(i64::from(self.read16(at)? as i16))
    }

    /// A `DateTimeType`'s seconds: second, minute, hour, day, month, year,
    /// each a word. Nothing is held to its range: an hour 24 is a day.
    fn date_time(&self, at: u32) -> Result<i64, super::Stop> {
        let [second, minute, hour] = [self.word(at)?, self.word(at + 2)?, self.word(at + 4)?];
        let [day, month, year] = [self.word(at + 6)?, self.word(at + 8)?, self.word(at + 10)?];
        Ok(days_to(year, month, day) * DAY + hour * 3600 + minute * 60 + second)
    }

    fn set_date_time(&mut self, at: u32, seconds: u32) -> Answer {
        let seconds = i64::from(seconds);
        let (days, rest) = (seconds / DAY, seconds % DAY);
        let (year, month, day) = date_of(days);
        let words = [
            rest % 60,
            rest / 60 % 60,
            rest / 3600,
            day,
            month,
            year,
            weekday(days),
        ];
        for (index, word) in words.into_iter().enumerate() {
            self.write16(at + index as u32 * 2, word as u16)?;
        }
        Ok(())
    }

    /// A `DateType`: seven bits of years from 1904, four of month, five of
    /// day. A year past 2031 loses its high bits
    /// [measured: case:time#date/from days, 46752].
    fn set_date(&mut self, at: u32, days: i64) -> Answer {
        let (year, month, day) = date_of(days);
        self.write16(at, (((year - 1904) & 0x7F) << 9 | month << 5 | day) as u16)
    }

    fn date(word: u16) -> i64 {
        let (year, month, day) = (
            i64::from(word >> 9),
            i64::from(word >> 5 & 15),
            i64::from(word & 31),
        );
        days_to(1904 + year, month, day)
    }

    /// `void TimSecondsToDateTime(UInt32 seconds, DateTimePtr dateTimeP)`.
    pub(super) fn tim_seconds_to_date_time(&mut self) -> Answer {
        self.set_date_time(self.arg32(4)?, self.arg32(0)?)
    }

    /// `UInt32 TimDateTimeToSeconds(DateTimePtr dateTimeP)`, as the ROM
    /// counts it in 32 bits: four years of 1,461 days for each four from
    /// 1904, shifted as unsigned, then 366 and 365 a year for the rest,
    /// multiplied in 16 bits, the months and days after; days by 86,400,
    /// the hour by 3,600 unsigned, the minute by 60 [read out: +$43DA2 to
    /// +$43E32]. So a year before 1904 wraps: 1903-12-31 is 49F9E080
    /// [measured: case:time#to seconds].
    pub(super) fn tim_date_time_to_seconds(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let [second, minute] = [self.word(at)?, self.word(at + 2)?];
        let hour = self.read16(at + 4)?;
        let [day, month, year] = [self.word(at + 6)?, self.word(at + 8)?, self.word(at + 10)?];
        let years = (year - 1904) as i16;
        let mut days = ((i32::from(years) as u32) >> 2).wrapping_mul(1461);
        let rest = years % 4;
        if rest != 0 {
            days = days.wrapping_add(366 + ((u32::from((rest - 1) as u16) * 365) & 0xFFFF));
        }
        let within = days_to(year, month, day) - days_to(year, 1, 1);
        let seconds = days
            .wrapping_add(within as u32)
            .wrapping_mul(86_400)
            .wrapping_add(u32::from(hour) * 3600)
            .wrapping_add((minute * 60) as u32)
            .wrapping_add(second as u32);
        self.cpu.registers.d[0] = seconds;
        Ok(())
    }

    /// `void TimAdjust(DateTimePtr dateTimeP, Int32 adjustment)`: below
    /// the first second it is the first second
    /// [measured: case:time#adjust/1904-1-1 0:0:0, -1]. Past the
    /// last, midnight as 31 December 2031 begins, that; past what 32 bits
    /// hold, round again to the first [read out: Palm III ROM 3.0 +$43D3C;
    /// measured: case:smalledges#the last day, #round again].
    pub(super) fn tim_adjust(&mut self) -> Answer {
        self.adjust_date_time(self.arg32(0)?, i64::from(self.arg32(4)? as i32))
    }

    /// A `DateTimeType` so many seconds later.
    pub(super) fn adjust_date_time(&mut self, at: u32, by: i64) -> Answer {
        // The last it goes on to, midnight as the last day begins.
        const LAST: u32 = 4_039_286_400;
        let to = self.date_time(at)? + by;
        let seconds = if by < 0 { to.max(0) as u32 } else { (to as u32).min(LAST) };
        self.set_date_time(at, seconds)
    }

    /// `Int16 DaysInMonth(Int16 month, Int16 year)`. Of a month there is
    /// none of, 30 or 31, as from August on [read out: Palm III ROM 3.0
    /// +$44064; measured: case:dmedges].
    pub(super) fn days_in_month(&mut self) -> Answer {
        let (month, year) = (
            self.word(self.cpu.registers.sp())?,
            self.word(self.cpu.registers.sp() + 2)?,
        );
        self.cpu.registers.d[0] = match month {
            1..=12 => days_in(month, year) as u32,
            0 => 30,
            month => 31 - (month as u32 & 1),
        };
        Ok(())
    }

    /// `Int16 DayOfWeek(Int16 month, Int16 day, Int16 year)`, from Sunday,
    /// and `DayOfMonth`, which is the week of the month the day is in,
    /// from nought, times seven, and the day of the week: the fifth
    /// Thursday is 32 [measured: case:time#day of month].
    pub(super) fn day_of(&mut self, of_month: bool) -> Answer {
        let sp = self.cpu.registers.sp();
        let (month, day, year) = (self.word(sp)?, self.word(sp + 2)?, self.word(sp + 4)?);
        let weekday = weekday_of(month as u16, day as u16, year as u16)
            .unwrap_or_else(|| weekday(days_to(year, month, day)));
        let answer = if of_month {
            (day - 1) / 7 * 7 + weekday
        } else {
            weekday
        };
        self.cpu.registers.d[0] = answer as u32;
        Ok(())
    }

    /// `UInt32 DateToDays(DateType date)`. Past its twelve months, each
    /// month's start read from beyond the table of them: the thirteenth's
    /// a year, the fifteenth's 426 days, month nought's 1,998,816, a day
    /// more of each in a leap year [measured: case:datetodays, To Do PLUS's
    /// 0xFFFF of a to-do with no date]; the fourteenth's 395 [measured:
    /// case:smalledges#94 14].
    pub(super) fn date_to_days(&mut self) -> Answer {
        let word = self.arg16(0)?;
        let (year, month, day) = (1904 + i64::from(word >> 9), word >> 5 & 15, i64::from(word & 31));
        let start = match month {
            1..=13 => None,
            14 => Some(395),
            15 => Some(426),
            _ => Some(1_998_816),
        };
        let days = match start {
            None => Self::date(word),
            Some(start) => days_to(year, 1, 1) + start + i64::from(leap(year)) + day - 1,
        };
        self.cpu.registers.d[0] = days as u32;
        Ok(())
    }

    /// `void DateDaysToDate(UInt32 days, DatePtr date)`.
    pub(super) fn date_days_to_date(&mut self) -> Answer {
        self.set_date(self.arg32(4)?, i64::from(self.arg32(0)?))
    }

    /// `void DateSecondsToDate(UInt32 seconds, DatePtr date)`.
    pub(super) fn date_seconds_to_date(&mut self) -> Answer {
        self.set_date(self.arg32(4)?, i64::from(self.arg32(0)?) / DAY)
    }

    /// `void DateAdjust(DatePtr dateP, Int32 adjustment)`: no earlier than
    /// the first day and no later than the last. (A date left as it was
    /// and one held to the end are not told apart by what was measured.)
    pub(super) fn date_adjust(&mut self) -> Answer {
        let at = self.arg32(0)?;
        let to = Self::date(self.read16(at)?) + i64::from(self.arg32(4)? as i32);
        self.set_date(at, to.clamp(0, LAST_DAY))
    }

    /// `UInt16 SysBatteryInfo(Boolean set, UInt16 *warnThresholdP, UInt16
    /// *criticalThresholdP, Int16 *maxTicksP, SysBatteryKind *kindP,
    /// Boolean *pluggedIn, UInt8 *percentP)`, and `SysBatteryInfoV20`
    /// without the percent: what the emulator's battery read last
    /// (`battery_volts`), plugged in, and the thresholds, those given set
    /// first where they are to be; each volt kept as a level of 78 a
    /// hundred, and the ticks one less each tick [read out: Palm III ROM
    /// 3.0 +$61D2, +$644F8; measured: case:battery, case:macrocalls].
    pub(super) fn sys_battery_info(&mut self, percent: bool) -> Answer {
        let set = self.byte(self.cpu.registers.sp())? != 0;
        let mut pointers = [0; 4];
        for (index, pointer) in pointers.iter_mut().enumerate() {
            *pointer = self.arg32(2 + index as u32 * 4)?;
        }
        let [warning, critical, ticks, kind] = pointers;
        let now = self.events.ticks;
        if set {
            let level = |volts: u16| ((u32::from(volts) * 78 + 50) as u16 / 100) as u8;
            if warning != 0 {
                self.events.small.battery.warning = level(self.read16(warning)?);
            }
            if critical != 0 {
                self.events.small.battery.critical = level(self.read16(critical)?);
            }
            if ticks != 0 {
                self.events.small.battery.ticks = (self.read16(ticks)? as i16, now);
            }
            if kind != 0 {
                self.events.small.battery.kind = self.byte(kind)?;
            }
        }
        let battery = self.events.small.battery;
        let volts = |level: u8| (u16::from(level) * 100 + 39) / 78;
        let (count, from) = battery.ticks;
        let left = count.wrapping_sub(now.wrapping_sub(from) as i16);
        for (pointer, value) in [
            (warning, volts(battery.warning)),
            (critical, volts(battery.critical)),
            (ticks, left as u16),
        ] {
            if pointer != 0 {
                self.write16(pointer, value)?;
            }
        }
        let now_volts = self.battery_volts();
        let mut bytes = vec![(14, battery.kind), (18, 1)];
        if percent {
            bytes.push((22, percent_of(now_volts, battery.kind)));
        }
        for (at, value) in bytes {
            let pointer = self.arg32(at)?;
            if pointer != 0 {
                self.write(pointer, &[value])?;
            }
        }
        self.cpu.registers.d[0] = u32::from(now_volts);
        Ok(())
    }

    /// `void SysBatteryDialog(void)`: the system's alert of a battery low,
    /// or very low, where it is; and the thresholds and ticks for the next
    /// time [read out: Palm III ROM 3.0 +$43C6E; measured:
    /// case:macrocalls, case:lowbattery, a full one].
    pub(super) fn sys_battery_dialog(&mut self) -> Answer {
        const FRM_ALERT: u16 = 0xA192;
        const VERY_LOW: u16 = 10003;
        const LOW: u16 = 10002;
        let volts = self.battery_volts();
        if volts < 210 {
            let alert = if volts < 180 { VERY_LOW } else { LOW };
            self.ask(FRM_ALERT, &super::streams::pushed().word(alert))?;
        }
        // The levels of 0.01, 1.80 and 2.10 volts.
        let (warning, ticks) = match volts {
            ..180 => (1, 18_000),
            180..=190 => (140, 60_000_u16 as i16),
            191..=220 => (140, 18_000),
            _ => (164, i16::MAX),
        };
        self.events.small.battery.warning = warning;
        self.events.small.battery.ticks = (ticks, self.events.ticks);
        Ok(())
    }

    /// The tick by `until` at which the system's timer queues the low
    /// battery's key, if it does: the first it runs at with the ticks run
    /// out, or the battery under its warning, and 6,000 gone since the
    /// last [read out: +$64746 to +$64792; measured: case:lowbattery].
    fn battery_key_by(&self, until: u32) -> Option<u32> {
        let battery = self.events.small.battery;
        let (count, from) = battery.ticks;
        let out = i64::from(from) + i64::from(count) + 1;
        let since = i64::from(battery.asked) + i64::from(BATTERY_EACH) + 1;
        let first = out.max(since);
        if first > i64::from(until) {
            return None;
        }
        // While the pen is down too, from its touch, before it is seen down,
        // to its lift, the battery not read again till then: a tap is the
        // alert's to take [read out: +$64650; measured: case:corpus/walk2500,
        // case:corpus/walk2522, case:corpus/walk2533, their traces; a stroke
        // from 5972 to 6052 traced, the key at 6002].
        let taken = self.events.presses.iter().map(|&(down, lift, _)| (down, lift));
        let held = taken.chain(self.pen_waiting()).filter_map(|(down, lift)| {
            let at = i64::from(down.saturating_sub(PEN_SEEN)).max(first);
            (at <= i64::from(lift)).then_some(at as u32)
        });
        let runs = self.timer_runs(until).into_iter().filter(|&at| i64::from(at) >= first);
        runs.chain(held).filter(|&at| at <= until).min()
    }

    /// The low battery's key queued, if it is due: whether it was.
    fn battery_key_due(&mut self) -> bool {
        let now = self.events.ticks;
        let Some(at) = self.battery_key_by(now) else {
            return false;
        };
        self.events.small.battery.asked = at;
        self.events.small.battery.ticks = (BATTERY_EACH as i16, at);
        self.enqueue_key([super::system::LOW_BATTERY, 0, super::events::COMMAND]);
        true
    }

    /// The tick by `until` at which the system's timer queues the key that
    /// turns the device off, if it does: the first it runs at with more
    /// gone since anything was done than the auto-off time, where there is
    /// one, and each tick after till something is [read out: +$64794 to
    /// +$647C0; measured: case:autooff].
    fn auto_off_by(&self, until: u32) -> Option<u32> {
        let seconds = u32::from(self.auto_off_seconds());
        if seconds == 0 {
            return None;
        }
        let (reset, asked) = self.events.small.used;
        let lifts = self.events.presses.iter().map(|&(down, lift, _)| (down, lift)).chain(self.pen_waiting());
        let pens = lifts.flat_map(|(down, lift)| [down, lift]);
        let now = self.events.ticks;
        let (past, mut coming): (Vec<u32>, Vec<u32>) =
            pens.chain(self.button_keys()).filter(|&at| at <= until).partition(|&at| at <= now);
        let mut used = past.into_iter().max().unwrap_or(0).max(reset);
        coming.sort_unstable();
        if asked > used {
            let next = coming.first().copied().unwrap_or(u32::MAX);
            return Some(asked + 1).filter(|&at| at <= until && at < next);
        }
        // Between what is done and what is next.
        let runs = self.timer_runs(until);
        for next in coming.into_iter().chain([u32::MAX]) {
            let first = used.saturating_add(seconds * 100).saturating_add(1);
            if let Some(&at) = runs.iter().find(|&&at| at >= first && at < next) {
                return Some(at);
            }
            used = next;
        }
        None
    }

    /// Something done, by which the auto-off time is counted again. The
    /// timer, run each tick once it was out, finds so the tick after, and
    /// goes on from there [read out: +$647C0; measured: case:autooff].
    pub(super) fn used_now(&mut self) {
        if self.events.small.used.1 != 0 {
            self.events.small.timer_again.push(self.events.ticks + 1);
        }
        self.events.small.used = (self.events.ticks, 0);
    }

    /// The tick by `until` at which the system's timer queues a key of its
    /// own, the low battery's or the one that turns the device off.
    pub(super) fn timer_key_by(&self, until: u32) -> Option<u32> {
        self.battery_key_by(until).into_iter().chain(self.auto_off_by(until)).min()
    }

    /// The timer's keys queued, where one is due: whether one was.
    pub(super) fn timer_key_due(&mut self) -> bool {
        /// As many as the queue holds and more.
        const MOST: usize = 64;
        let battery = self.battery_key_due();
        let mut off = false;
        for _ in 0..MOST {
            let Some(at) = self.auto_off_by(self.events.ticks) else {
                break;
            };
            self.events.small.used.1 = at;
            self.enqueue_key([super::system::AUTO_OFF, 0, super::events::COMMAND]);
            off = true;
        }
        battery || off
    }

    /// A dialog of the system's waiting, an alarm gone off or the low
    /// battery's key come before the next thing asked for, and what they
    /// show shown over it: whether one did [measured:
    /// case:corpus/batterydialog, case:dialogalarm].
    pub(super) fn dialog_woken(&mut self) -> Result<bool, super::Stop> {
        if !self.key_come_first()? {
            return Ok(false);
        }
        for key in self.keys_queued() {
            if !self.waking_key_shown(key)? {
                self.enqueue_key(key);
            }
        }
        self.woken_by_button_over()?;
        Ok(true)
    }

    /// The button that turned the device on again, off while a dialog
    /// waited: its program asked for, or the key dropped [measured:
    /// case:offdialog#date book, #alert].
    fn woken_by_button_over(&mut self) -> Answer {
        let on = |key: &[u16; 3]| key[0] == super::events::HARD_KEYS && key[2] & super::events::POWERED_ON != 0;
        let (buttons, others): (Vec<_>, Vec<_>) = self.keys_queued().into_iter().partition(on);
        for key in others {
            self.enqueue_key(key);
        }
        if !buttons.is_empty() {
            // Its event, with the pen's point in the dialog's window
            // [measured: case:offover2#keyboard].
            self.pen_here()?;
            self.hard_button(0)?;
        }
        Ok(())
    }

    /// An alarm gone off, or the low battery's key queued, before the next
    /// thing asked for, the time passing to it: whether one was.
    pub(super) fn key_come_first(&mut self) -> Result<bool, super::Stop> {
        self.read_pen_requests();
        let Some((_, next)) = self.next_coming() else {
            return Ok(false);
        };
        let alarm = self.next_alarm_tick().filter(|&alarm| alarm < next);
        // One a hard button sets off comes after the button's [measured:
        // case:corpus/wwalk305, its trace].
        let battery = self.timer_key_by(next).filter(|&at| at < next);
        let Some(at) = alarm.into_iter().chain(battery).min() else {
            return Ok(false);
        };
        if at > self.events.ticks {
            self.pictures_until(Some(at.saturating_sub(1)))?;
            self.woken_at(at);
        }
        self.alarms_due()?;
        self.timer_key_due();
        Ok(true)
    }

    /// What an alarm's key or the battery's shows, if it is one of them.
    pub(super) fn waking_key_shown(&mut self, [key, _, modifiers]: [u16; 3]) -> Result<bool, super::Stop> {
        match key {
            _ if modifiers != super::events::COMMAND => return Ok(false),
            super::alarms::ALARM_KEY => self.alarms_shown()?,
            super::system::LOW_BATTERY => self.sys_battery_dialog()?,
            super::system::AUTO_OFF => self.sys_sleep()?,
            _ => return Ok(false),
        }
        Ok(true)
    }

    /// What comes up over a dialog that waits shown: whether the program
    /// was asked to stop from it, the dialog under it to close too; or was
    /// already, before the dialog was called [measured: case:stopcalls].
    pub(super) fn dialog_left_over(&mut self) -> Result<bool, super::Stop> {
        if self.stop_queued() {
            return Ok(true);
        }
        while self.dialog_woken()? {
            if self.stop_queued() {
                return Ok(true);
            }
        }
        Ok(false)
    }

    /// Waiting for ever, the low battery's key come before the next tap:
    /// whether it did. One a hard button sets off comes after the button's,
    /// to the program it runs [measured: case:corpus/dialogsleft, its
    /// trace].
    pub(super) fn battery_key_before_tap(&mut self) -> bool {
        let Some((_, tap)) = self.next_coming() else {
            return false;
        };
        let Some(at) = self.timer_key_by(tap) else {
            return false;
        };
        if at == tap && self.button_keys().contains(&at) {
            return false;
        }
        self.events.ticks = self.events.ticks.max(at);
        self.timer_key_due()
    }

    /// The emulator's battery, in hundredths of a volt, from the level the
    /// system keeps [read out: Palm III ROM 3.0 +$623A to +$624C].
    ///
    /// The emulator has no battery: a conversion is answered with what the
    /// pen's last left, 255 less its column, and with every bit set when
    /// there is none since the last conversion [measured:
    /// case:batteryplace]. The system's timer converts it `BATTERY_AGAIN`
    /// after it last ran, and it runs as the pen is lifted too, but only
    /// where as long has passed since the last conversion; a level within
    /// 19 of the one kept moves it by an eighth, or by one [read out:
    /// +$64626 to +$6472C; measured: case:batterytaps, case:batterypen,
    /// case:batteryagain].
    fn battery_volts(&self) -> u16 {
        let mut kept = BATTERY_BOOT;
        let mut last = None;
        for at in self.battery_reads() {
            kept = smoothed(kept, self.battery_converted(at, last));
            last = Some(at);
        }
        (kept * 100 + 39) / 78
    }

    /// The ticks the system has converted the battery at.
    pub(super) fn battery_reads(&self) -> Vec<u32> {
        let mut reads: Vec<u32> = Vec::new();
        for at in self.timer_runs(self.events.ticks) {
            if reads.last().is_none_or(|last| at >= last + BATTERY_AGAIN) {
                reads.push(at);
            }
        }
        reads
    }

    /// The ticks by `now` the system's timer runs at.
    fn timer_runs(&self, now: u32) -> Vec<u32> {
        let mut runs: Vec<u32> = Vec::new();
        let mut run = |at: u32| {
            if at <= now {
                runs.push(at);
            }
        };
        let mut due = BATTERY_READ;
        // Those a busy program has not come to yet with those it has
        // [measured: case:corpus/tjtaps, its trace].
        let waiting = self.pen_waiting().filter(|&(down, _)| down <= now);
        let taken = self.events.presses.iter().map(|&(down, lift, _)| (down, lift));
        // A hard button's key has it run, and the timer goes on as it was
        // [measured: case:corpus/balloonkeys, its trace].
        let buttons = self.button_keys().into_iter().filter(|&at| at <= now);
        let pens = taken.chain(waiting).map(|(down, lift)| (down, lift, true));
        let again = self.events.small.timer_again.iter().filter(|&&at| at <= now).map(|&at| (at + PEN_SEEN, at, true));
        let mut ran: Vec<(u32, u32, bool)> = pens.chain(buttons.map(|at| (at, at, false))).chain(again).collect();
        ran.sort_unstable();
        for (down, lift, pen) in ran {
            // Not with the pen down, from its touch on [read out: Palm III
            // ROM 3.0 +$6469C; measured: case:corpus/launcherbeam, due two
            // ticks after one].
            let before = if pen { down.saturating_sub(PEN_SEEN) } else { down };
            while due <= before.min(now) {
                run(due);
                due += BATTERY_AGAIN;
            }
            run(lift);
            if pen {
                due = lift.saturating_add(BATTERY_AGAIN);
            }
        }
        while due <= now {
            run(due);
            due += BATTERY_AGAIN;
        }
        runs
    }

    /// What a conversion at a tick is answered with, the system's last one
    /// at another: the pen's column since that and since the program's own
    /// conversions, or every bit set; the first of all, the pen never
    /// down, the emulator's pen where it starts, column 80.
    fn battery_converted(&self, at: u32, last: Option<u32>) -> u16 {
        let own = self.events.small.level_reads.iter().filter(|&&read| read < at).max();
        let last = last.max(own.copied());
        let pen = self.events.presses.iter().rev().find(|&&(down, _, _)| down < at);
        match (pen, last) {
            (Some(&(_, lift, x)), last) if last.is_none_or(|last| lift > last) => 255 - x.clamp(0, 255) as u16,
            (None, None) => 175,
            _ => 255,
        }
    }

    /// `UInt16 HwrBatteryLevel(void)`: what the emulator's battery is
    /// converted to now [measured: case:hwrcalls, case:batterylevel].
    pub(super) fn hwr_battery_level(&mut self) -> Answer {
        let now = self.events.ticks;
        let system = self.battery_reads().last().copied();
        let level = self.battery_converted(now, system);
        self.events.small.level_reads.push(now);
        self.answer_number(i32::from(level))
    }

    /// `Err HwrDelay(UInt32 microseconds)`: a timer's turns of some 15
    /// microseconds counted, none for fewer than 15 [read out: Palm III
    /// ROM 3.0 +$4086; measured: case:hwrcalls]. The timer turns on its
    /// own, every 249 clocks, and the loop asks after it every 30, so that
    /// a delay ends as it turns, however far into a turn it was asked for
    /// [measured: case:corpus/tjtaps, 25,760 of a hundred microseconds,
    /// 2,240 clocks apart or 2,480, traced].
    pub(super) fn hwr_delay(&mut self) -> Answer {
        // The timer's turn; in, to its flag's first clearing; from a
        // clearing to the first look at the flag, from one look to the
        // next, and from the look that finds it turned to the clearing
        // after; and from the last of those out.
        const TURN: u64 = 249;
        const IN: u64 = 340;
        const FIRST: u64 = 38;
        const LOOK: u64 = 30;
        const CLEAR: u64 = 32;
        const OUT: u64 = 48;
        let asked = u64::from(self.arg32(0)?);
        let turns = if asked < 15 { 0 } else { (asked + (asked >> 4) + (asked >> 8)) >> 4 };
        // What the system does each tick is not in the program's clocks,
        // and the timer turns on through it: the flag is up as the
        // interrupt is over, whatever turns went by in it, but one lost.
        let mut passed = u64::from(self.events.ticks) * TICKS_OWN;
        let mut tick = self.cycles_counted + CYCLES_PER_TICK;
        let mut cleared = self.cpu.cycles + IN;
        // A tick's edge before the flag is first cleared ends no turn.
        if turns > 0 && cleared >= tick {
            tick += CYCLES_PER_TICK;
            passed += TICKS_OWN;
        }
        for _ in 0..turns {
            let turned = ((cleared + passed) / TURN + 1) * TURN - passed;
            let looks = turned.saturating_sub(cleared + FIRST).div_ceil(LOOK);
            let next = cleared + FIRST + looks * LOOK + CLEAR;
            cleared = if next >= tick {
                let resumed = tick.max(cleared) + LOOK / 2 + CLEAR;
                tick += CYCLES_PER_TICK;
                passed += TICKS_OWN;
                resumed
            } else {
                next
            };
        }
        self.cpu.cycles = cleared + OUT;
        // What the host sees meanwhile, before the program draws on.
        self.spent();
        self.pictures_meanwhile()
    }

    /// `Err HwrDockSignals(UInt16 *stateP)`: 1 [measured: case:hwrcalls].
    pub(super) fn hwr_dock_signals(&mut self) -> Answer {
        self.write16(self.arg32(0)?, 1)?;
        self.answer_number(0)
    }

    /// `UInt32 TimGetAlarm(void)`: nought, no alarm set [measured:
    /// case:hwrcalls], else the next one's seconds [measured:
    /// case:pastends].
    pub(super) fn tim_get_alarm(&mut self) -> Answer {
        self.cpu.registers.d[0] = self.next_alarm().unwrap_or(0);
        Ok(())
    }

    /// `UInt16 SysTicksPerSecond(void)`.
    pub(super) fn sys_ticks_per_second(&mut self) -> Answer {
        self.cpu.registers.d[0] = 100;
        Ok(())
    }
}

/// The tick at which the emulator's battery is first read, and
/// `SysBatteryInfo` answers what it reads: the same on both ROMs, counted
/// from the system's start, 140 ticks after the release ROM's probe is
/// launched at 968 and 132 after the debug ROM's at 976 [measured:
/// case:battery, sampled by a tick; case:launchticks].
const BATTERY_READ: u32 = 1_110;

/// The ticks from one of the battery's reads to the next, 500 on both
/// ROMs [measured: case:batteryagain, sampled by a tick].
const BATTERY_AGAIN: u32 = 500;

/// The level the system keeps from its start: 3.26 volts [measured:
/// case:battery, before the first read].
const BATTERY_BOOT: u16 = 254;

/// The level kept, given a new one [read out: +$646AE to +$64722].
fn smoothed(kept: u16, new: u16) -> u16 {
    if new.abs_diff(kept) > 19 {
        return new;
    }
    let mean = (7 * kept + new + 4) >> 3;
    if mean != kept {
        mean
    } else if new > kept {
        mean + 1
    } else if new < kept {
        mean - 1
    } else {
        mean
    }
}

/// How full batteries of a kind are at so many hundredths of a volt:
/// between these, all from 90 percent on. Alkaline (0), tens of percents;
/// Nickel-cadmium (1), by steps of its own; any other, from 1.60 to 3.00 alike
/// [read out: +$5FE6 to +$61B0].
fn percent_of(volts: u16, kind: u8) -> u8 {
    const ALKALINE: [(u16, u16); 11] = [
        (160, 0),
        (210, 10),
        (225, 20),
        (233, 30),
        (238, 40),
        (243, 50),
        (248, 60),
        (254, 70),
        (262, 80),
        (275, 90),
        (300, 100),
    ];
    const NICAD: [(u16, u16); 7] = [(200, 0), (225, 5), (230, 10), (235, 20), (240, 60), (250, 90), (260, 100)];
    const OTHER: [(u16, u16); 2] = [(160, 0), (300, 100)];
    // Up to a step and with it, nickel-cadmium's; up to it alone, the alkaline's.
    let (steps, with): (&[(u16, u16)], bool) = match kind {
        0 => (&ALKALINE, false),
        1 => (&NICAD, true),
        _ => (&OTHER, false),
    };
    let last = steps.len() - 1;
    let volts = volts.clamp(steps[0].0, steps[last].0);
    let step = steps[1..last].iter().filter(|&&(from, _)| if with { volts > from } else { volts >= from }).count();
    let ((from, low), (to, high)) = (steps[step], steps[step + 1]);
    let span = to - from;
    let percent = low + ((volts - from) * (high - low) + span / 2) / span;
    if percent >= 90 { 100 } else { percent as u8 }
}

/// The ticks from the pen's touch to its being seen down.
const PEN_SEEN: u32 = 8;

/// The ticks the battery is asked about at the least after, and those it
/// has at the start.
const BATTERY_EACH: u32 = 6_000;

/// What the system keeps of the battery: the levels it warns at and sleeps
/// at, the ticks till it asks and the tick they were counted from, the
/// kind, and the tick it last asked.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) struct Battery {
    warning: u8,
    critical: u8,
    ticks: (i16, u32),
    pub(super) kind: u8,
    asked: u32,
}

impl Default for Battery {
    /// 2.00 and 0.79 volts, alkaline [measured: case:battery].
    fn default() -> Self {
        Self { warning: 156, critical: 62, ticks: (BATTERY_EACH as i16, 0), kind: 0, asked: 0 }
    }
}

/// The seconds from 1904 to 1998, the year both references' clocks are in
/// after their cold boot.
const CLOCK_START: u32 = 0xB0D0_8D00;

/// The tick a program put on the device by the host's installer
/// (`oracle/host/install.lua`) is launched at: the tick the installer
/// tells, at whose edge it calls `SysUIAppSwitch`, and 1,763,820 clocks
/// later and the clocks of the launch's two looks into the program
/// (`launch_lookups`), as the OS launches it: fitted to the first calls of
/// 205 cases, traced, nine in ten within 2,000 [measured:
/// case:launchinstall],
/// what `SysAppStartup` then costs charged as it is called.
pub(super) fn installed_launch_ticks(installed: u32, looked: u64) -> (u32, u64) {
    let clocks = 1_763_820 + looked;
    (
        installed + u32::try_from(clocks / CYCLES_PER_TICK).unwrap_or(0),
        clocks % CYCLES_PER_TICK,
    )
}

/// The launch's looks into a program for its `pref` 0 and its `code` 1:
/// the first 27,268 clocks and 391 a resource before it, or where the
/// program holds none 14,746 and 391 a resource it holds; the second
/// 18,240 and 391 a resource before it (traced: Invaders, Free Cell,
/// Bridge and launchinstall, of 10, 22, 81 and 4 resources, within 60
/// clocks of each). `held` is whether the program holds a `pref` 0,
/// `passed` the resources a search for it passes.
pub(super) fn launch_lookups(held: bool, passed: f64, code: f64) -> u64 {
    let preference = if held { 27_268.0 } else { 14_746.0 } + 391.0 * passed;
    let clocks = preference + 18_240.0 + 391.0 * code;
    // Whole clocks, of a count of resources a program can hold.
    clocks.round().clamp(0.0, 1e12) as u64
}

/// The bytes of a program's resources that begin at an odd place in it.
pub(super) fn odd_bytes(prc: &[u8]) -> usize {
    const LIST: usize = 78;
    let count = prc.get(76..LIST).map_or(0, |count| usize::from(u16::from_be_bytes([count[0], count[1]])));
    let place = |index: usize| {
        let at = LIST + 10 * index + 6;
        let bytes = prc.get(at..at + 4).filter(|_| index < count)?;
        Some(u32::from_be_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]) as usize)
    };
    (0..count)
        .filter_map(|index| Some((place(index)?, place(index + 1).unwrap_or(prc.len()))))
        .filter(|(from, _)| from % 2 != 0)
        .map(|(from, to)| to.saturating_sub(from))
        .sum()
}

/// The tick a program is launched at on the reference: the system's ticks
/// since it started, the host's time to install the program counted, a
/// tick each 10,013 bytes, 16.4 clocks a byte, as `MemMove` copies them:
/// 968 for a program of 1,598 bytes, 969 of 16,638, 971 of 31,638, and the
/// clocks into it: the smallest 43,580 in, where its first call, and those
/// of the other two, are traced to within 0.002 of a tick. The release
/// ROM's: the debug ROM's are eight later [measured: case:launchticks,
/// case:launchticks2, case:launchticks3]. A byte of a resource at an odd
/// place in the program costs as much again, `MemMove` copying it a byte
/// at a time (case:offover3, traced: `code` 1 after a menu of 95 bytes).
/// Those hold four resources; more of them 7,000 clocks and 55,000 each to
/// the tenth, 78,000 each past it, as the program is put on the device
/// (fifteen programs of five to sixteen, traced: most within 10,000).
pub(super) fn launch_ticks(bytes: usize, odd: usize, resources: usize) -> (u32, u64) {
    let more = match u64::try_from(resources.saturating_sub(4)).unwrap_or(0) {
        0 => 0,
        more => 7_000 + 55_000 * more.min(6) + 78_000 * more.saturating_sub(6),
    };
    // In thousandths of a clock.
    let bytes = i64::try_from(bytes.saturating_add(odd)).unwrap_or(i64::MAX / 32_000);
    let past = u64::try_from(43_580_000 + 16_035 * (bytes - 1_598)).unwrap_or(0) / 1_000 + more;
    (
        968 + u32::try_from(past / CYCLES_PER_TICK).unwrap_or(0),
        past % CYCLES_PER_TICK,
    )
}

/// The clock's seconds into 1998 on the release ROM, its ticks taken from
/// them: a second turns as the ticks reach a hundred, 2:02:21 am at ticks
/// 968 to 971, 2:02:22 at 1047, 2:02:23 at 1159. The clock was set as
/// the system started, and goes on as a program is launched later
/// [measured: case:launchticks, case:launchticks2, case:launchinstall,
/// case:launchinstall2, case:launchinstall3].
pub(super) const BOOT_SECONDS: u32 = 7_332;

impl Engine {
    /// `UInt32 TimGetSeconds(void)`: the first of 1998, 2:02:21 am as the
    /// program is launched, and the ticks gone since, a hundred a second.
    /// Each reference's clock is the same run to run but its own, 15:11:07
    /// on the debug ROM; this is the release ROM's [measured:
    /// case:launchticks].
    ///
    /// The clock is read within the call, and its second turns within the
    /// tick, as its interrupt does (`second_within`): Dali Clock's loop
    /// is ended by the read of it that the device's is (traced).
    pub(super) fn tim_get_seconds(&mut self) -> Answer {
        /// The clocks of the call past its reading the clock.
        const AFTER: u64 = 1_700;
        /// The clock's second turns before its interrupt is counted, by 530
        /// clocks: 420 puts Dali Clock's loop a read too long, and 650 BPM
        /// Delay's two too short (traced).
        const EARLY: u64 = 530;
        let now = self.cpu.cycles;
        self.cpu.cycles = now.saturating_sub(AFTER).max(self.cycles_counted);
        self.spent();
        let yet = self.to_second_turning() > EARLY;
        self.cpu.cycles = now;
        self.cpu.registers.d[0] = self.seconds_now() - u32::from(yet);
        Ok(())
    }

    /// `void TimSetSeconds(UInt32 seconds)`: the clock set, to go on from
    /// there: midnight shows as 12:00 am seconds after [measured:
    /// case:prefgeneral#launch]. Read at once, the reference's clock is two
    /// seconds on from what was set, which no probe records.
    pub(super) fn tim_set_seconds(&mut self) -> Answer {
        // The first second of a minute is the next: the clock's seconds
        // are never set to nought [read out: +$192F8; measured:
        // case:clockwakes].
        let asked = self.arg32(0)?;
        let clocks = self.time_set_cost()?;
        let seconds = asked.wrapping_add(u32::from(asked % 60 == 0));
        self.events.times_set += 1;
        let now = CLOCK_START.wrapping_add(seconds_of(self.events.ticks));
        self.events.clock = seconds.wrapping_sub(now);
        let before = self.events.midnight;
        self.events.midnight = self.midnight_from(self.events.ticks);
        self.past_midnight(0, before);
        // The auto-off time begun again [read out: +$17F98].
        self.used_now();
        // The alarms looked at, and whatever waits woken: what ends the
        // next wait comes after a `nilEvent` [read out: Palm III ROM 3.0's
        // `AlmAlarmCallback`; measured: case:clockwakes].
        self.alarms_told();
        self.evt_wakeup()?;
        self.tell_time_set(clocks as u64)
    }

    /// Every program told that the time is set, launched with command 4 in
    /// the databases' order [read out: +$1937A, `SysBroadcastActionCode`;
    /// measured: case:timetold]: the one that runs, as a subcall, and those
    /// installed beside it. The ROM's, which come after, are not run: what
    /// they take is in the `clocks` of it all (`time_set_cost`), of which
    /// 2.99 ticks go before the first is launched and 2.34 before each next
    /// (six programs', traced).
    fn tell_time_set(&mut self, clocks: u64) -> Answer {
        const TIME_CHANGE: u16 = 4;
        const FIRST: u64 = 492_000;
        const NEXT: u64 = 385_000;
        let (mut left, mut before) = (clocks, FIRST);
        for kind in [*b"appl", *b"panl"].map(u32::from_be_bytes) {
            for (id, ..) in self.search_order().into_iter().filter(|&(_, is, _)| is == kind).collect::<Vec<_>>() {
                // One with no code is passed by, its launch in error
                // [measured: case:launcherdeleteother].
                let runs = id == super::launched::SELF
                    || self.ram_program(id)?.is_some_and(|(_, held)| held.iter().any(|(kind, id, _)| kind.0 == *b"code" && *id == 1));
                if runs {
                    let passed = before.min(left);
                    (left, before) = (left - passed, NEXT);
                    self.cpu.cycles += passed;
                    self.spent();
                    self.launch_now(id, TIME_CHANGE, 0)?;
                }
            }
        }
        self.cpu.cycles += left;
        Ok(())
    }

    /// The clock, in seconds from the first of 1904.
    pub(super) fn seconds_now(&self) -> u32 {
        self.seconds_unstalled(self.clock_ticks())
    }

    /// The clocks to the interrupt of the second that this tick begins, yet
    /// to come: nought where none is.
    pub(super) fn to_second_turning(&self) -> u64 {
        let ticks = self.clock_ticks();
        if seconds_of(ticks) == seconds_of(ticks.saturating_sub(1)) {
            return 0;
        }
        let into = self.cpu.cycles.saturating_sub(self.cycles_counted);
        super::events::second_within(ticks).map_or(0, |at| at.saturating_sub(into))
    }

    /// The ticks with those the clock's midnights passed uncounted.
    ///
    /// Midnight's own tick is the last of the day before; the next, and
    /// those after, past the ticks uncounted.
    pub(super) fn clock_ticks(&self) -> u32 {
        let (ticks, midnight) = (self.events.ticks, self.events.midnight);
        match ticks.checked_sub(midnight) {
            None => ticks,
            Some(0) => ticks - 1,
            Some(since) => ticks + STALL * (1 + since / (DAY_TICKS - STALL)),
        }
    }

    fn seconds_unstalled(&self, ticks: u32) -> u32 {
        CLOCK_START
            .wrapping_add(self.events.clock)
            .wrapping_add(seconds_of(ticks))
    }

    /// The tick of the next midnight after one, no midnight having passed
    /// since the clock was set. As the clock's day turns, the ROM's
    /// interrupt waits, no other let in, for its second to turn twice [read
    /// out: Palm III ROM 3.0 +$1945E to +$19494]: two seconds pass and no
    /// tick is counted [measured: case:midnight].
    pub(super) fn midnight_from(&self, ticks: u32) -> u32 {
        let left = DAY_TICKS / 100 - self.seconds_unstalled(ticks) % (DAY_TICKS / 100);
        ticks + to_next_second(ticks) + 100 * (left - 1)
    }
}

/// The seconds the ticks have counted, as the release ROM's clock turns:
/// at ticks 973, 1073 and 1173, 27 a hundred before the hundreds (the
/// debug ROM's at 1072, 1172 and 1272) [measured: case:secondturn].
fn seconds_of(ticks: u32) -> u32 {
    (ticks + SECOND_TURNS) / 100
}

/// A day, in ticks.
const DAY_TICKS: u32 = 8_640_000;

/// The ticks that go by uncounted at midnight: two seconds', but for the one
/// counted as the interrupt ends.
pub(super) const STALL: u32 = 199;

/// The first midnight, the clock not set: it starts at one.
pub(super) const FIRST_MIDNIGHT: u32 = DAY_TICKS - SECOND_TURNS;

/// How long before the hundreds of ticks the clock's second turns.
const SECOND_TURNS: u32 = 27;

/// The ticks to the clock's next second.
pub(super) fn to_next_second(ticks: u32) -> u32 {
    100 - (ticks + SECOND_TURNS) % 100
}

const MONTHS: [&str; 12] = [
    "January",
    "February",
    "March",
    "April",
    "May",
    "June",
    "July",
    "August",
    "September",
    "October",
    "November",
    "December",
];

/// A time as text in a `TimeFormatType` [measured: case:timetext]: the
/// minutes two digits, the hour none padded; twelve hours but in the
/// formats of 24, midnight twelve; "am" and "pm" after a space.
pub(super) fn time_text(hours: u8, minutes: u8, format: u8) -> Option<String> {
    let twelve = if hours.is_multiple_of(12) {
        12
    } else {
        hours % 12
    };
    let half = if hours < 12 { "am" } else { "pm" };
    Some(match format {
        0 => format!("{twelve}:{minutes:02}"),
        1 => format!("{twelve}:{minutes:02} {half}"),
        2 => format!("{hours}:{minutes:02}"),
        3 => format!("{twelve}.{minutes:02}"),
        4 => format!("{twelve}.{minutes:02} {half}"),
        5 => format!("{hours}.{minutes:02}"),
        6 => format!("{twelve} {half}"),
        7 => format!("{hours}"),
        8 => format!("{hours},{minutes:02}"),
        _ => return None,
    })
}

/// A date as text in a `DateFormatType` [measured: case:timetext]: the
/// short formats' year two digits, the long ones' whole, of two digits at
/// least [measured: case:shuffles]; the months' names
/// English, of three letters but in format 10.
pub(super) fn date_text(month: u8, day: u8, year: u16, format: u8) -> Option<String> {
    let yy = year % 100;
    // Of a month there is none of, only the formats of numbers alone.
    let name = usize::from(month).checked_sub(1).and_then(|month| MONTHS.get(month));
    if name.is_none() && !matches!(format, 0..=6 | 12) {
        return None;
    }
    let name = name.copied().unwrap_or_default();
    let short = name.get(..3).unwrap_or_default();
    // A number of three digits cut to its first two, but a day last of all
    // [measured: case:smalledges#255/123/1998 12].
    let cut = |number: u8| if number > 99 { number / 10 } else { number };
    let (whole, month, day) = (day, cut(month), cut(day));
    Some(match format {
        0 => format!("{month}/{day}/{yy:02}"),
        1 => format!("{day}/{month}/{yy:02}"),
        2 => format!("{day}.{month}.{yy:02}"),
        3 => format!("{day}-{month}-{yy:02}"),
        4 => format!("{yy:02}/{month}/{day}"),
        5 => format!("{yy:02}.{month}.{day}"),
        6 => format!("{yy:02}-{month}-{day}"),
        7 => format!("{short} {day}, {year:02}"),
        8 => format!("{day} {short} {year:02}"),
        9 => format!("{day}. {short} {year:02}"),
        10 => format!("{name} {year:02}"),
        11 => format!("{day} {short}, {year:02}"),
        12 => format!("{year:02}.{month}.{whole}"),
        13 => format!("{year:02} {short} {day}"),
        14 => format!("{short} '{yy:02}"),
        _ => return None,
    })
}

impl Engine {
    /// `void TimeToAscii(UInt8 hours, UInt8 minutes, TimeFormatType
    /// timeFormat, Char *pString)`: each argument a byte, the first of the
    /// word pushed.
    pub(super) fn time_to_ascii(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (hours, minutes, format) = (self.byte(sp)?, self.byte(sp + 2)?, self.byte(sp + 4)?);
        let Some(text) = time_text(hours, minutes, format) else {
            return fault(format!("TimeToAscii in format {format}: not 3.0's"));
        };
        self.write_string(self.arg32(6)?, text.as_bytes())
    }

    /// `void DateToAscii(UInt8 months, UInt8 days, UInt16 years,
    /// DateFormatType dateFormat, Char *pString)`. Format 15 is not 3.0's:
    /// the release ROM writes nothing, the debug ROM fills the string with
    /// 0xFE [measured: case:timetext, first recorded].
    pub(super) fn date_to_ascii(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (month, day) = (self.byte(sp)?, self.byte(sp + 2)?);
        let (year, format) = (self.arg16(4)?, self.byte(sp + 6)?);
        let Some(text) = date_text(month, day, year, format) else {
            return fault(format!(
                "DateToAscii of {month}/{day}/{year} in format {format}: not measured"
            ));
        };
        self.write_string(self.arg32(8)?, text.as_bytes())
    }

    /// `void DateToDOWDMFormat(UInt8 months, UInt8 days, UInt16 years,
    /// DateFormatType dateFormat, Char *pString)`: the day of the week's
    /// three letters, a space, and the date as `DateToAscii` gives it:
    /// "Thu 1/1/98" [measured: case:datedetails, the Date Book's Details].
    pub(super) fn date_to_dow_dm_format(&mut self) -> Answer {
        let sp = self.cpu.registers.sp();
        let (month, day) = (self.byte(sp)?, self.byte(sp + 2)?);
        let (year, format) = (self.arg16(4)?, self.byte(sp + 6)?);
        let Some(date) = date_text(month, day, year, format) else {
            return fault(format!(
                "DateToDOWDMFormat of {month}/{day}/{year} in format {format}: not measured"
            ));
        };
        let Some(weekday) = weekday_of(u16::from(month), u16::from(day), year) else {
            return fault(format!("DateToDOWDMFormat of month {month}: what lies past its months"));
        };
        let name = ["Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"][weekday as usize];
        let text = format!("{name} {date}");
        self.write_string(self.arg32(8)?, text.as_bytes())
    }

    fn write_string(&mut self, at: u32, text: &[u8]) -> Answer {
        self.write(at, text)?;
        self.write(at + text.len() as u32, &[0])
    }
}
