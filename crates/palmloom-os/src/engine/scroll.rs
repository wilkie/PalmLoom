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

use super::window::Mode;
use super::{Answer, Engine};

const ATTR: u32 = 10;
const VALUE: u32 = 12;
const MIN: u32 = 14;
const MAX: u32 = 16;
const PAGE: u32 = 18;
/// The attributes: drawn by the form, and showing what it has to scroll.
const VISIBLE: u16 = 0x4000;
const SHOWN: u16 = 0x1000;
/// The fewest rows a car has.
const LEAST_CAR: i32 = 10;

impl Engine {
    /// `void SclSetScrollBar(ScrollBarPtr bar, Int16 value, Int16 min,
    /// Int16 max, Int16 pageSize)`: the value kept to the range, and the
    /// bar drawn again where the form has drawn it.
    pub(super) fn scl_set_scroll_bar(&mut self) -> Answer {
        let bar = self.arg32(0)?;
        let [value, min, max, page] = [
            self.arg16(4)? as i16,
            self.arg16(6)? as i16,
            self.arg16(8)? as i16,
            self.arg16(10)? as i16,
        ];
        let value = value.min(max).max(min);
        for (field, word) in [(VALUE, value), (MIN, min), (MAX, max), (PAGE, page)] {
            self.write16(bar + field, word as u16)?;
        }
        if self.read16(bar + ATTR)? & VISIBLE == 0 || self.forms.active == 0 {
            return Ok(());
        }
        let was = self.draw;
        self.draw = self.forms.active;
        let drawn = self.draw_scroll_bar(bar);
        self.draw = was;
        drawn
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

    /// A scroll bar drawn in the draw window: erased, and then as above.
    pub(super) fn draw_scroll_bar(&mut self, bar: u32) -> Answer {
        let bounds @ [left, top, _, height] = self.rect_at(bar)?;
        let attr = self.read16(bar + ATTR)?;
        let [value, min, max, page] = [VALUE, MIN, MAX, PAGE]
            .map(|field| self.read16(bar + field).map(|word| i32::from(word as i16)));
        let (value, min, max, page) = (value?, min?, max?, page?);
        // Nothing to scroll: it erased where it showed, else what is
        // there left [measured: case:mail#launch, Mail's list drawn
        // under its scroll bar before the bar is].
        if max <= min {
            if attr & SHOWN != 0 {
                self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
            }
            return self.write16(bar + ATTR, (attr | VISIBLE) & !SHOWN);
        }
        self.rectangle_in_draw(bounds, 0, Mode::Erase)?;
        self.write16(bar + ATTR, attr | VISIBLE | SHOWN)?;
        let middle = left + 3;
        let bottom = top + height - 1;
        for row in 0..4 {
            self.rectangle_in_draw([middle - row, top + 1 + row, 2 * row + 1, 1], 0, Mode::Draw)?;
            self.rectangle_in_draw(
                [middle - row, bottom - 1 - row, 2 * row + 1, 1],
                0,
                Mode::Draw,
            )?;
        }
        let track_top = top + 6;
        let track = height - 12;
        self.rectangle_in_draw(
            [left + 2, track_top, 3, track],
            0,
            Mode::Gray { from: (0, 1) },
        )?;
        let car = (track * page / (max - min + page)).max(LEAST_CAR);
        let car_top = track_top + (track - car) * (value - min) / (max - min);
        self.rectangle_in_draw([left + 2, car_top - 1, 3, car + 2], 0, Mode::Erase)?;
        self.rectangle_in_draw([left + 2, car_top, 3, car], 0, Mode::Draw)
    }
}
