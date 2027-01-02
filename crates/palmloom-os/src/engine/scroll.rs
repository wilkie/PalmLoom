//! Scroll bars [measured: case:scrollbar]: drawn only with something to
//! scroll, the maximum past the minimum. Then, in the bar's bounds, an
//! arrow up below its top row, of rows 1, 3, 5 and 7 wide about its
//! middle column; an arrow down above its bottom row, the same upside down;
//! and between them, a row apart from each, the track: twelve rows fewer
//! than the bar, three columns wide in from the bar's left by two, gray,
//! a dot on where x and y together are odd, whatever the bar: the probe's
//! two bars and Memo Pad's, a row apart in their tops, agree only so
//! [measured: case:memodelete#launch]. On it the car, those three columns solid,
//! a row above and below it erased: as tall as the track is to the page
//! and the range together as the page is, rounded down, and never fewer
//! than ten rows; as far down the rest of the track as the value is
//! through the range, rounded down.

use super::forms::PEN_SHORT;
use super::window::Mode;
use super::{Answer, Engine, Stop};

/// The events of a scroll bar under the pen.
pub(super) const SCL_ENTER: u16 = 32;
const SCL_EXIT: u16 = 33;
pub(super) const SCL_REPEAT: u16 = 34;
/// The ticks from a repeat to the next, the pen held [measured:
/// case:scrollpen#down held: ten repeats the pen held 1,020 ms, two held
/// 200; a scout of their times, 1, 11, ... 91 ticks after the enter event
/// was taken].
const SCROLL_REPEAT: u32 = 10;

const ATTR: u32 = 10;
const VALUE: u32 = 12;
const MIN: u32 = 14;
const MAX: u32 = 16;
const PAGE: u32 = 18;
/// How far down the car the pen took it, and how far down the track the
/// car was then.
const PEN_IN_CAR: u32 = 20;
const TAKEN_AT: u32 = 22;
/// The attributes: drawn by the form, and showing what it has to scroll.
const USABLE: u16 = 0x8000;
const VISIBLE: u16 = 0x4000;
const SHOWN: u16 = 0x1000;
/// Of the attributes, the pen on the part it went down on: an arrow black.
const PRESSED: u16 = 0x2000;
/// Of the attributes, the part the pen went down on.
const PART: u16 = 0x0F00;
const ARROW_UP: u8 = 0;
const ARROW_DOWN: u8 = 1;
const PAGE_UP: u8 = 2;
const PAGE_DOWN: u8 = 3;
const CAR: u8 = 4;
/// The fewest rows a car has.
const LEAST_CAR: i32 = 10;

/// Where a scroll bar's parts are, in rows of the window, or in columns of
/// one no higher than it is wide.
struct BarParts {
    arrow: i32,
    track_top: i32,
    track: i32,
    car: i32,
    car_top: i32,
}

impl BarParts {
    /// The parts of a bar of those bounds: its value, least, most and page.
    fn of([left, top, wide, height]: [i32; 4], [value, min, max, page]: [i32; 4]) -> Self {
        let (top, long) = if wide > height { (left, wide) } else { (top, height) };
        let arrow = wide.min(height) / 2 + 3;
        let track = long - 2 * arrow;
        let car = (track * page / (max - min + page)).max(LEAST_CAR);
        let along = if max == min { 0 } else { (track - car) * (value - min) / (max - min) };
        Self { arrow, track_top: top + arrow, track, car, car_top: top + arrow + along }
    }
}

impl Engine {
    /// `void SclSetScrollBar(ScrollBarPtr bar, Int16 value, Int16 min,
    /// Int16 max, Int16 pageSize)`: the value kept to the range, and the
    /// bar drawn again where the form has drawn it, unless it is as it was
    /// already [measured: case:sclcalls#set the same, #set as it was].
    pub(super) fn scl_set_scroll_bar(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        let [value, min, max, page] = [
            self.arg16(4)? as i16,
            self.arg16(6)? as i16,
            self.arg16(8)? as i16,
            self.arg16(10)? as i16,
        ];
        if max < min {
            return super::fatal("ScrollBar.c", 524, "Invalid scroll parameter");
        }
        let value = value.min(max).max(min);
        let mut same = true;
        for (field, word) in [(VALUE, value), (MIN, min), (MAX, max), (PAGE, page)] {
            same &= self.read16(bar + field)? == word as u16;
            self.write16(bar + field, word as u16)?;
        }
        if same || self.read16(bar + ATTR)? & VISIBLE == 0 {
            return Ok(());
        }
        self.draw_scroll_bar(bar)
    }

    /// `SclSetScrollBar`'s clocks: of a bar shown that it changes, drawn
    /// again; of one left as it is, next to nothing. One it erases is
    /// charged nothing, not measured.
    pub(super) fn scroll_bar_cost(&self) -> Result<f64, Stop> {
        let bar = self.arg32(0)?;
        let [value, min, max] = [self.arg16(4)? as i16, self.arg16(6)? as i16, self.arg16(8)? as i16];
        let asked = [value.min(max).max(min) as u16, min as u16, max as u16, self.arg16(10)?];
        let mut same = true;
        for (field, word) in [VALUE, MIN, MAX, PAGE].into_iter().zip(asked) {
            same &= self.read16(bar + field)? == word;
        }
        if same || max <= min || self.read16(bar + ATTR)? & VISIBLE == 0 {
            return Ok(531.0);
        }
        self.bar_clocks(bar, asked)
    }

    /// A bar drawn as it is set, in its form or by `SclDrawScrollBar`; one
    /// with nothing to scroll 500, and erased where it was
    /// drawn before (case:offover3, traced: its
    /// form's bar 106,000, where ours charged none).
    pub(super) fn bar_drawn_clocks(&self, bar: u32) -> Result<f64, Stop> {
        let [value, min, max, page] = [VALUE, MIN, MAX, PAGE].map(|field| self.read16(bar + field));
        let set = [value?, min?, max?, page?];
        if set[2] as i16 <= set[1] as i16 {
            if self.read16(bar + ATTR)? & VISIBLE != 0 {
                let [_, _, width, height] = self.rect_at(bar)?;
                return Ok(1_000.0 + self.erased_clocks(width, height));
            }
            return Ok(500.0);
        }
        self.bar_clocks(bar, set)
    }

    /// A bar's value, least, most and page drawn: 61,600, each stretch of
    /// gray above and below the car 11,900 and 477 a row, and the car 160 a
    /// row (case:trapcost28, its two bars; case:todonotekey's four, traced,
    /// within 600).
    fn bar_clocks(&self, bar: u32, set: [u16; 4]) -> Result<f64, Stop> {
        let [value, min, max, page] = set.map(|word| i32::from(word as i16));
        let parts = BarParts::of(self.rect_at(bar)?, [value, min, max, page]);
        let gray = f64::from(parts.track - parts.car);
        let stretches = f64::from(u8::from(value > min) + u8::from(value < max));
        Ok(61_600.0 + 11_900.0 * stretches + 477.0 * gray + 160.0 * f64::from(parts.car))
    }

    /// `void SclGetScrollBar(ScrollBarPtr bar, Int16 *valueP, Int16
    /// *minP, Int16 *maxP, Int16 *pageSizeP)`.
    pub(super) fn scl_get_scroll_bar(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        for (index, field) in [VALUE, MIN, MAX, PAGE].into_iter().enumerate() {
            let word = self.read16(bar + field)?;
            self.write16(self.arg32(4 + index as u32 * 4)?, word)?;
        }
        Ok(())
    }

    /// `void SclDrawScrollBar(ScrollBarType *bar)`: drawn in the window
    /// drawn in, whether its form has been or not [measured:
    /// case:sclcalls#before, something].
    pub(super) fn scl_draw_scroll_bar(&mut self) -> Answer {
        self.draw_scroll_bar(self.arg32(0)?)
    }

    /// `Boolean SclHandleEvent(ScrollBarType *bar, const EventType
    /// *event)`: of a bar showing with something to scroll, the pen down
    /// in it, its `sclEnterEvent` queued, and its own enter and repeat
    /// events; no other [read out: +$50188; measured: case:sclcalls].
    pub(super) fn scl_handle_event(&mut self) -> Answer {
        let (bar, event) = (self.arg32(0)?, self.arg32(4)?);
        let live = self.read16(bar + ATTR)? & USABLE != 0
            && self.scroll_bar_shown(bar)?
            && self.read16(bar + MIN)? != self.read16(bar + MAX)?;
        let own = self.read16(event + 8)? == self.read16(bar + 8)?;
        let handled = match self.read16(event)? {
            super::forms::PEN_DOWN_EVENT if live => {
                let within = Self::contains(self.rect_at(bar)?, self.event_point(event)?);
                if within {
                    let mut data = self.read16(bar + 8)?.to_be_bytes().to_vec();
                    data.extend_from_slice(&bar.to_be_bytes());
                    self.enqueue_made_of(event, SCL_ENTER, true, &data)?;
                }
                within
            }
            kind @ (SCL_ENTER | SCL_REPEAT) if live && own => {
                if self.read32(event + 10)? != bar {
                    return super::fault("SclHandleEvent: another bar of the same id: not measured");
                }
                if kind == SCL_ENTER {
                    self.scroll_bar_entered(event)?
                } else {
                    self.scroll_bar_repeated(event)?
                }
            }
            _ => false,
        };
        self.cpu.registers.d[0] = u32::from(handled);
        Ok(())
    }

    /// Whether a scroll bar shows, drawn with something to scroll.
    pub(super) fn scroll_bar_shown(&mut self, bar: u32) -> Result<bool, Stop> {
        Ok(self.read16(bar + ATTR)? & (VISIBLE | SHOWN) == VISIBLE | SHOWN)
    }

    /// A bar's parts, along its longer side, as the ROM sizes them [read out: Palm III
    /// ROM 3.0 +$4FA36 to +$4FC10, its `GetArrowLen`, `GetDragLen`,
    /// `GetCarLen` and `GetCarPos`]: each arrow half its shorter side and three
    /// rows, the track the rest; the car the page's share of the track, ten
    /// rows at least, and where it is the value's share of what is left.
    fn bar_parts(&mut self, bar: u32) -> Result<BarParts, Stop> {
        let bounds = self.rect_at(bar)?;
        let [value, min, max, page] = [VALUE, MIN, MAX, PAGE]
            .map(|field| self.read16(bar + field).map(|word| i32::from(word as i16)));
        Ok(BarParts::of(bounds, [value?, min?, max?, page?]))
    }

    /// The bounds of a bar's part, in the active window: its arrows, the
    /// track above and below the car, or the car [read out: +$4FC18].
    fn part_bounds(&mut self, bar: u32, part: u8) -> Result<[i32; 4], Stop> {
        let [left, top, wide, height] = self.rect_at(bar)?;
        let BarParts { arrow, track_top, track, car, car_top } = self.bar_parts(bar)?;
        let (from, tall) = match part {
            ARROW_UP => (track_top - arrow, arrow),
            ARROW_DOWN => (track_top + track, arrow),
            PAGE_UP => (track_top, car_top - track_top),
            PAGE_DOWN => (car_top + car, track_top + track - car_top - car),
            _ => (car_top, car),
        };
        Ok(if wide > height { [from, top, tall, height] } else { [left, from, wide, tall] })
    }

    /// Where a point is along a bar: its row, or its column in one wider
    /// than high.
    fn along(&self, bar: u32, (x, y): (i32, i32)) -> Result<i32, Stop> {
        let [_, _, wide, height] = self.rect_at(bar)?;
        Ok(if wide > height { x } else { y })
    }

    /// The pen come on or gone off the part it holds: an arrow inverted
    /// [read out: Palm III ROM 3.0 +$503A6 to +$50414, `InvertRegion`;
    /// measured: case:barheld].
    fn press_part(&mut self, bar: u32, part: u8, on: bool) -> Answer {
        let attr = self.read16(bar + ATTR)?;
        if (attr & PRESSED != 0) == on {
            return Ok(());
        }
        self.write16(bar + ATTR, attr ^ PRESSED)?;
        if part > ARROW_DOWN {
            return Ok(());
        }
        let bounds = self.part_bounds(bar, part)?;
        self.rectangle_in_draw(bounds, 0, Mode::Invert)
    }

    /// `sclEnterEvent`: the part under the pen kept as the bar's own, and
    /// the bar's value moved as it says, drawn, and a repeat queued, timed
    /// now, of the value before and after; nothing to move, the pen
    /// followed till there is or it is lifted, and the exit queued
    /// [measured: case:scrollpen, case:scrollparts; read out: +$5022E].
    pub(super) fn scroll_bar_entered(&mut self, event: u32) -> Result<bool, Stop> {
        let bar = self.read32(event + 10)?;
        self.read_pen_requests();
        let point = self.event_point(event)?;
        let mut part = ARROW_UP;
        while part < CAR && !Self::contains(self.part_bounds(bar, part)?, point) {
            part += 1;
        }
        let attr = self.read16(bar + ATTR)? & !(PART | PRESSED);
        self.write16(bar + ATTR, attr | u16::from(part) << 8)?;
        if part == CAR {
            if !self.pen_down_now() {
                return self.car_let_go(event, bar);
            }
            let BarParts { car_top, track_top, .. } = self.bar_parts(bar)?;
            let along = self.along(bar, point)?;
            self.write16(bar + PEN_IN_CAR, (along - car_top) as u16)?;
            self.write16(bar + TAKEN_AT, (car_top - track_top) as u16)?;
            self.forms.car = Some((bar, along - car_top, 0));
            let value = self.car_value(bar, point)?;
            self.forms.car = Some((bar, along - car_top, value));
            return self.car_moved(event, bar, value);
        }
        let now = self.events.ticks;
        self.part_held(event, bar, part, now)
    }

    /// An event's point.
    fn event_point(&self, event: u32) -> Result<(i32, i32), Stop> {
        Ok((
            i32::from(self.read16(event + 4)? as i16),
            i32::from(self.read16(event + 6)? as i16),
        ))
    }

    /// Where the pen is, in the active window: its row the one it was at
    /// where it is within two of it [read out: +$50320;
    /// measured: case:scrollparts#wobble, #moved].
    fn settled(&mut self, row: &mut i32) -> Result<(i32, i32), Stop> {
        let (x, y) = self.pen_point();
        let (left, top) = self.active_origin()?;
        let y = i32::from(y - top);
        if (y - *row).abs() > 2 {
            *row = y;
        }
        Ok((i32::from(x - left), *row))
    }

    /// An arrow or the track held: the value moved once it is due and the
    /// pen on the part, or by it, ten pixels about an arrow, ten each side
    /// of the track, and a repeat queued; the pen lifted, the exit
    /// [read out: +$50298 to +$50506; measured: case:scrollparts].
    fn part_held(&mut self, event: u32, bar: u32, part: u8, due: u32) -> Result<bool, Stop> {
        let [left, top, wide, tall] = self.part_bounds(bar, part)?;
        let [_, _, whole, height] = self.rect_at(bar)?;
        let (over, down) = match part {
            ARROW_UP | ARROW_DOWN => (10, 10),
            _ if whole > height => (0, 10),
            _ => (10, 0),
        };
        let near = [left - over, top - down, wide + 2 * over, tall + 2 * down];
        let page = i32::from(self.read16(bar + PAGE)? as i16);
        let step = match part {
            ARROW_UP => -1,
            ARROW_DOWN => 1,
            PAGE_UP => -page,
            _ => page,
        };
        let value = self.read16(bar + VALUE)? as i16;
        let [min, max] = [MIN, MAX].map(|field| self.read16(bar + field).map(|word| word as i16));
        let moved = (i32::from(value) + step).clamp(i32::from(min?), i32::from(max?)) as i16;
        let mut row = self.event_point(event)?.1;
        // Of a tap, five ticks less, as a repeating button's.
        // As it is entered, only whether the pen is down then [read out:
        // Palm III ROM 3.0 +$5031C, +$5041C; measured: case:tapzoo#3].
        let entering = due == self.events.ticks;
        let short = if entering || !self.drag_timed().is_empty() { 0 } else { PEN_SHORT };
        loop {
            let point = self.settled(&mut row)?;
            if self.pen_up_by(due + short) || self.pen_up_by(self.events.ticks) {
                return self.scroll_bar_exit(event, bar, row);
            }
            let on = Self::contains(near, point);
            self.pictures_taken(Some(self.events.ticks.saturating_sub(1)))?;
            self.press_part(bar, part, on)?;
            if self.events.ticks >= due && moved != value && on {
                return self.scroll_repeat(event, bar, (value, moved), point);
            }
            self.events.ticks += 1;
        }
    }

    /// The value the car taken gives, the pen at a point of the active
    /// window: its top where the pen is, less how far down it the pen took
    /// it, through the track as the value through the range, rounded down,
    /// kept to the range; the pen off the bar, more than ten rows below its
    /// end, the value it was taken at [measured: case:scrolldrag; a scout
    /// of its edge, 147 rows in, 148 off, the bar's end at 138]; ten
    /// off its sides and top as well [read out: Palm III ROM 3.0 +$502C6].
    fn car_value(&mut self, bar: u32, (x, y): (i32, i32)) -> Result<i16, Stop> {
        let Some((_, taken, save)) = self.forms.car else {
            return Ok(self.read16(bar + VALUE)? as i16);
        };
        let [left, top, wide, height] = self.rect_at(bar)?;
        let on = Self::contains([left - 10, top - 10, wide + 20, height + 20], (x, y));
        // On it, drawn again without its arrows [read out: +$503B4 and
        // +$500B4; measured: case:barheld#car, the track over them].
        self.press_part(bar, CAR, on)?;
        if !on {
            return Ok(save);
        }
        let [min, max] = [MIN, MAX].map(|field| self.read16(bar + field).map(|word| i32::from(word as i16)));
        let (min, max) = (min?, max?);
        let BarParts { track_top, track, car, .. } = self.bar_parts(bar)?;
        let value = ((self.along(bar, (x, y))? - taken - track_top) * (max - min)).div_euclid(track - car) + min;
        Ok(value.clamp(min, max) as i16)
    }

    /// The car's event come with the pen up already: the value where the car
    /// was taken last, the minimum for one never taken, and a repeat if
    /// that moves it, else the exit [read out: Palm III ROM 3.0 +$502FA,
    /// +$5046E; measured: case:sclcalls2].
    fn car_let_go(&mut self, event: u32, bar: u32) -> Result<bool, Stop> {
        let [now, min, max] =
            [VALUE, MIN, MAX].map(|field| self.read16(bar + field).map(|word| i32::from(word as i16)));
        let (now, min, max) = (now?, min?, max?);
        let taken = i32::from(self.read16(bar + TAKEN_AT)? as i16);
        let BarParts { track, car, .. } = self.bar_parts(bar)?;
        if track == car {
            return super::fault("a scroll bar's car as tall as its track let go: not measured");
        }
        let value = ((max - min) * taken / (track - car) + min).clamp(min, max);
        let mut row = self.event_point(event)?.1;
        if value == now {
            return self.scroll_bar_exit(event, bar, row);
        }
        let point = self.settled(&mut row)?;
        self.scroll_repeat(event, bar, (now as i16, value as i16), point)
    }

    /// The car taken: its value set to what the pen gives, if not what it
    /// is, drawn, and a repeat queued; else the pen
    /// followed, each sample of it, until it gives another or is lifted,
    /// and then the exit [measured: case:scrolldrag].
    fn car_moved(&mut self, event: u32, bar: u32, value: i16) -> Result<bool, Stop> {
        let mut value = value;
        let mut point = self.event_point(event)?;
        loop {
            let now = self.read16(bar + VALUE)? as i16;
            if value != now {
                return self.scroll_repeat(event, bar, (now, value), point);
            }
            if !self.pen_down_now() {
                self.forms.car = None;
                return self.scroll_bar_exit(event, bar, point.1);
            }
            self.events.ticks += 2;
            // The pictures due before the car next moves.
            self.pictures_taken(Some(self.events.ticks.saturating_sub(1)))?;
            point = self.settled(&mut point.1)?;
            value = self.car_value(bar, point)?;
        }
    }

    /// The bar's value moved, drawn, and its repeat queued, timed now, the
    /// pen at a point.
    fn scroll_repeat(
        &mut self,
        event: u32,
        bar: u32,
        (was, value): (i16, i16),
        point: (i32, i32),
    ) -> Result<bool, Stop> {
        self.write16(bar + VALUE, value as u16)?;
        let drawn = self.draw_scroll_bar(bar);
        drawn?;
        let mut data = self.read16(bar + 8)?.to_be_bytes().to_vec();
        data.extend_from_slice(&bar.to_be_bytes());
        data.extend_from_slice(&was.to_be_bytes());
        data.extend_from_slice(&value.to_be_bytes());
        data.extend_from_slice(&self.events.ticks.to_be_bytes());
        self.enqueue_made_of(event, SCL_REPEAT, true, &data)?;
        self.pointed(point)?;
        Ok(true)
    }

    /// `sclRepeatEvent`: the pen held to ten ticks after the repeat's
    /// time, the value moved again and another repeat queued, timed then;
    /// lifted before, the exit queued. Handled either way [measured:
    /// case:scrollpen; the pen held five ticks less than asked, as a
    /// repeating button's].
    pub(super) fn scroll_bar_repeated(&mut self, event: u32) -> Result<bool, Stop> {
        let bar = self.read32(event + 10)?;
        if self.forms.car.is_some_and(|(taken, _, _)| taken == bar) {
            let value = self.read16(bar + VALUE)? as i16;
            return self.car_moved(event, bar, value);
        }
        self.read_pen_requests();
        let part = ((self.read16(bar + ATTR)? & PART) >> 8) as u8;
        if part == CAR {
            return if self.pen_down_now() {
                super::fault("a car's repeat with it not taken, the pen down: not measured")
            } else {
                self.car_let_go(event, bar)
            };
        }
        let due = self.read32(event + 18)? + SCROLL_REPEAT;
        self.part_held(event, bar, part, due)
    }

    /// The pen waited on to be lifted, and the exit queued, of the value
    /// as it is, twice, and the point it was lifted at, its row settled.
    fn scroll_bar_exit(&mut self, event: u32, bar: u32, row: i32) -> Result<bool, Stop> {
        if let Some(until) = self.pen_until() {
            self.pictures_taken(Some(until.saturating_sub(1)))?;
        }
        self.track_pen();
        let part = ((self.read16(bar + ATTR)? & PART) >> 8) as u8;
        self.press_part(bar, part, false)?;
        let mut row = row;
        let point = self.settled(&mut row)?;
        let value = self.read16(bar + VALUE)?;
        let mut data = self.read16(bar + 8)?.to_be_bytes().to_vec();
        data.extend_from_slice(&bar.to_be_bytes());
        data.extend_from_slice(&value.to_be_bytes());
        data.extend_from_slice(&value.to_be_bytes());
        self.enqueue_lifted(event, SCL_EXIT, &data, point)?;
        Ok(true)
    }

    /// A scroll bar drawn in the draw window: erased, and then as above.
    pub(super) fn draw_scroll_bar(&mut self, bar: u32) -> Answer {
        let bounds @ [left, top, wide, height] = self.rect_at(bar)?;
        let attr = self.read16(bar + ATTR)?;
        let [min, max] = [MIN, MAX].map(|field| self.read16(bar + field).map(|word| i32::from(word as i16)));
        let (min, max) = (min?, max?);
        // Nothing to scroll: its place erased where it was drawn before,
        // showing or not, else what is there left [read out: +$50064;
        // measured: case:sclcalls#nothing to scroll; case:mail#launch,
        // Mail's list drawn under its scroll bar before the bar is].
        if max <= min {
            if attr & VISIBLE != 0 {
                self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
            }
            return self.write16(bar + ATTR, (attr | VISIBLE) & !SHOWN);
        }
        self.write16(bar + ATTR, attr | VISIBLE | SHOWN)?;
        // Each arrow lines widening a column each side a row, from the
        // middle column, as many as its rows less two [read out: Palm III
        // ROM 3.0 +$4FD2E, `DrawArrow`]; the track, the car's columns, in
        // gray, and the car black, the row above it erased but at the
        // least value, and below it but at the most; what is beside them
        // is left [read out: +$4FE5E and +$4FE9C, `DrawPageScrollRegion`
        // and `DrawScrollCar`; measured: case:sclcalls#something].
        let BarParts { arrow, track_top, track, car, car_top } = self.bar_parts(bar)?;
        let across = wide > height;
        let pressed = attr & PRESSED != 0;
        if across && !pressed {
            // Both arrows down: of one wider than high the system draws no
            // others [read out: +$500CA to +$50108; measured: case:barheld].
            for from in [left, track_top + track] {
                for row in 0..height - 2 {
                    let line = [from + arrow / 2 - row, top + height - 2 - row, 2 * row + 1, 1];
                    self.rectangle_in_draw(line, 0, Mode::Draw)?;
                }
            }
        }
        let middle = left + wide / 2;
        let bottom = top + height - 1;
        for row in 0..if across || pressed { 0 } else { arrow - 2 } {
            self.rectangle_in_draw([middle - row, top + 1 + row, 2 * row + 1, 1], 0, Mode::Draw)?;
            self.rectangle_in_draw(
                [middle - row, bottom - 1 - row, 2 * row + 1, 1],
                0,
                Mode::Draw,
            )?;
        }
        if across {
            return self.draw_car_across(bar);
        }
        let gray = [left + 2, track_top, wide - 4, track];
        self.rectangle_in_draw(gray, 0, Mode::Erase)?;
        self.rectangle_in_draw(gray, 0, Mode::Gray { from: (0, 1) })?;
        let value = i32::from(self.read16(bar + VALUE)? as i16);
        for (apart, row) in [(value > min, car_top - 1), (value < max, car_top + car)] {
            if apart {
                self.rectangle_in_draw([left + 2, row, wide - 4, 1], 0, Mode::Erase)?;
            }
        }
        self.rectangle_in_draw([left + 2, car_top, wide - 4, car], 0, Mode::Draw)
    }
    /// The track and car of a bar wider than high: each in from its ends by
    /// two columns, as a higher one's is, and the lines about the car
    /// erased above and below it all the same.
    fn draw_car_across(&mut self, bar: u32) -> Answer {
        for part in [PAGE_UP, PAGE_DOWN] {
            let [left, top, wide, height] = self.part_bounds(bar, part)?;
            // One of fewer than four columns, or none, is filled back from
            // where it would begin [measured: case:barheld].
            let (from, across) = (left + 2, wide - 4);
            let gray = [from.min(from + across), top, across.abs(), height];
            self.rectangle_in_draw(gray, 0, Mode::Erase)?;
            self.rectangle_in_draw(gray, 0, Mode::Gray { from: (0, 1) })?;
        }
        let [value, min, max] = [VALUE, MIN, MAX].map(|field| self.read16(bar + field).map(|word| word as i16));
        let (value, min, max) = (value?, min?, max?);
        let [left, top, wide, height] = self.part_bounds(bar, CAR)?;
        for (apart, row) in [(value > min, top - 1), (value < max, top + height)] {
            if apart {
                self.rectangle_in_draw([left + 2, row, wide - 4, 1], 0, Mode::Erase)?;
            }
        }
        self.rectangle_in_draw([left + 2, top, wide - 4, height], 0, Mode::Draw)
    }
}
